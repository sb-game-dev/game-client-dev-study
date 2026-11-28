# 맵 파일 기반 모델 자동 등록 + 인스턴싱

> 맵툴은 **애니메이션 없는 장식 모델**을 배치하고 **Transform + 모델 경로**만 저장한다. 이 문서는 그 흐름을 이렇게 바꾸는 방법을 정리한다.
>
> 1. **맵툴**: 모델 원형을 손으로 등록하지 않는다. 정해 둔 폴더를 탐색해서 자동으로 등록하고, 콤보에도 자동으로 들어간다.
> 2. **클라이언트**: 로더가 **맵 파일을 먼저 읽고** 거기 적힌 모델만 자동으로 등록한다. 맵툴에서 무엇을 배치했는지 사람이 기억하지 않아도 된다.
> 3. **클라이언트**: 같은 모델을 쓰는 장식은 **인스턴싱 객체 하나**로 묶어서 그린다.
>
> 맵 파일 형식은 **지금 그대로(A 방식)** 둔다. 각 단계는 **목표 → 수정 파일 → 코드(블록별 설명) → 확인 → 주의** 순서다.

---

## 목차

- [0. 전체 그림](#0-전체-그림)
- [1단계. Engine — 맵 파일 공용 함수 CMapFile](#1단계-engine--맵-파일-공용-함수-cmapfile)
- [2단계. 맵툴 — 폴더 탐색으로 모델 등록](#2단계-맵툴--폴더-탐색으로-모델-등록)
- [3단계. 맵툴 — Save / Load를 CMapFile로](#3단계-맵툴--save--load를-cmapfile로)
- [4단계. 클라이언트 — 레벨별 맵 파일 표](#4단계-클라이언트--레벨별-맵-파일-표)
- [5단계. 클라이언트 — 로더가 맵 파일로 모델 자동 등록](#5단계-클라이언트--로더가-맵-파일로-모델-자동-등록)
- [6단계. 클라이언트 — CLevel::Load_Scene 정리](#6단계-클라이언트--clevelload_scene-정리)
- [7단계. 인스턴싱 — CStaticProp_Instance](#7단계-인스턴싱--cstaticprop_instance)
- [8단계. 인스턴싱 — 같은 모델끼리 묶어서 생성](#8단계-인스턴싱--같은-모델끼리-묶어서-생성)
- [9. 주의와 남은 작업](#9-주의와-남은-작업)

---

## 0. 전체 그림

### 바뀌기 전

```
맵툴 Loader_MapTool   모델 원형을 한 줄씩 Add_Prototype  ← 모델 추가할 때마다 코드 수정
맵툴 Save_Scene       ─▶ 맵 파일 [프로토타입 태그, 위치, 쿼터니언, 크기, 메시 경로] × N
클라 CLoader          모델 원형을 한 줄씩 Add_Prototype  ← 맵툴에서 뭘 썼는지 알아야 함
클라 CLevel::Load_Scene  객체마다 CStaticProp 하나씩 Clone     ← 같은 모델도 드로우콜 N번
```

### 바뀐 뒤

```
맵툴 Loader_MapTool
 └ s_ModelFolders 폴더 탐색 → CMapFile::Register_Models → 콤보 자동 (Get_ModelTags)

맵툴 Save_Scene / Load_Scene
 └ CMapFile::Write / Read   (형식은 그대로, 읽고 쓰는 코드만 한 곳으로)

클라 CLoader::Loading (서브 스레드)
 ├ 레벨별 수동 등록 (지형, 캐릭터 등 코드가 직접 쓰는 것)
 └ Get_MapFilePath(레벨) → CMapFile::Read → Collect_MeshPaths → Register_Models   ← 자동

클라 CLevel_XXX::Initialize
 └ Load_Scene_Instanced(같은 맵 파일)
     ├ 같은 메시 경로가 2개 이상 → CStaticProp_Instance 하나 (월드 행렬 배열)
     └ 1개뿐                   → CStaticProp 하나 (지금과 같음)
```

### 역할 나누기

| 위치 | 하는 일 |
|---|---|
| **Engine `CMapFile`** | 맵 파일 읽기/쓰기, 메시 경로 모으기, 모델 원형 등록. 맵툴과 클라이언트가 **같은 코드**를 쓴다 |
| **Engine `CStaticProp_Instance`** | 모델 하나 + 월드 행렬 배열을 인스턴싱으로 그린다 |
| **Engine `CLevel`** | `Load_Scene`(하나씩), `Load_Scene_Instanced`(묶어서) |
| **맵툴** | 폴더 탐색 목록만 들고 있다 |
| **클라이언트** | 레벨 → 맵 파일 경로 표만 들고 있다 |

- `CStaticProp`, `CMapObject`, `CLevel::Load_Scene`이 이미 Engine에 있으므로 새 클래스도 Engine에 둔다.
- 맵툴은 개별 편집(선택, 기즈모)이 필요해서 **인스턴싱을 쓰지 않는다.** 인스턴싱은 클라이언트에서만 쓴다. 맵 파일에는 객체가 여전히 하나씩 저장되므로 맵툴 쪽은 바뀌지 않는다.

### 맵 파일 형식 (그대로)

```
uint32 개수
반복 {
    uint32 길이 + wchar_t[길이]   프로토타입 태그   (예: Prototype_GameObject_StaticProp)
    float3 위치
    float4 쿼터니언 (xyzw)
    float3 크기
    uint32 길이 + wchar_t[길이]   메시 경로        (Normalize_AssetPath 결과, 예: levels/05_base_scenev2/structures/basket.bin)
}
```

- 메시 경로가 곧 **모델 원형 태그**다 (`CStaticProp::Change_Model`이 `Normalize_AssetPath(경로)`로 원형을 찾는다).
- 파일을 열 때는 `L"../../../Resource/" + 메시 경로`로 되돌린다. Windows는 대소문자를 구분하지 않아서 소문자 경로로도 열린다.

---

## 1단계. Engine — 맵 파일 공용 함수 CMapFile

**목표**: 맵 파일을 읽고 쓰는 코드, 모델을 등록하는 코드를 한 곳에 둔다. 지금은 같은 형식을 `CEditorUI::Save_Scene`, `CEditorUI::Load_Scene`, `CLevel::Load_Scene` 세 군데서 직접 `fread`/`fwrite`한다. 여기에 로더까지 더해지면 네 군데가 된다.

### 수정 파일

| 파일 | 내용 |
|---|---|
| `Engine/Public/MapFile.h` | 새 파일 |
| `Engine/Private/MapFile.cpp` | 새 파일 |
| `Engine` vcxproj | 두 파일 추가 |

> Engine 헤더를 추가했으므로 **Engine을 먼저 빌드**해서 `EngineSDK/Inc`에 복사되게 한다.

### 1-1. MapFile.h

```cpp
#pragma once
#include "Engine_Defines.h"

NS_BEGIN(Engine)

// 맵 파일 객체 하나 = 저장 형식 그대로
typedef struct tagMapFileEntry
{
    wstring_t strPrototypeTag = {};
    float3_t  vPosition = {};
    float4_t  vQuaternion = { 0.f, 0.f, 0.f, 1.f };
    float3_t  vScale = { 1.f, 1.f, 1.f };
    wstring_t strMeshPath = {};
}MAPFILE_ENTRY;

class ENGINE_DLL CMapFile final
{
public:
    static HRESULT  Read(const wstring_t& strPath, vector<MAPFILE_ENTRY>& OutEntries);
    static HRESULT  Write(const wstring_t& strPath, const vector<MAPFILE_ENTRY>& Entries);

    // 중복 없는 메시 경로 목록 (정규화된 경로)
    static vector<wstring_t> Collect_MeshPaths(const vector<MAPFILE_ENTRY>& Entries);

    // 경로마다 정적 모델 원형을 등록. 이미 있으면 건너뜀. 하나 실패해도 계속
    static HRESULT  Register_Models(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext,
                                    uint32_t iLevelIndex, const vector<wstring_t>& MeshPaths);

    // CMapObject::Apply_Transform과 같은 순서 (S * R * T)
    static matrix_t Make_WorldMatrix(const MAPFILE_ENTRY& Entry);

private:
    static bool_t   Is_StaticModel(const wstring_t& strFilePath);
};

NS_END
```

- 객체를 만들 필요가 없는 기능이라 **static 함수만** 둔다.
- `Make_WorldMatrix`를 여기 두는 이유: 인스턴싱(8단계)이 월드 행렬을 직접 만들 때 `CMapObject`와 **곱하는 순서가 조금이라도 다르면** 인스턴싱한 장식만 위치나 회전이 어긋난다. 한 함수를 같이 쓴다.

### 1-2. Read / Write

```cpp
#include "MapFile.h"
#include "GameInstance.h"
#include "Model.h"

namespace
{
    bool_t Read_String(FILE* pFile, wstring_t& strOut)
    {
        uint32_t iLength = {};
        if (1 != fread(&iLength, sizeof(uint32_t), 1, pFile) || iLength > MAX_PATH)
            return false;
        strOut.resize(iLength);
        return iLength == fread(strOut.data(), sizeof(wchar_t), iLength, pFile);
    }

    void Write_String(FILE* pFile, const wstring_t& str)
    {
        uint32_t iLength = static_cast<uint32_t>(str.length());
        fwrite(&iLength, sizeof(uint32_t), 1, pFile);
        fwrite(str.data(), sizeof(wchar_t), iLength, pFile);
    }
}

HRESULT CMapFile::Read(const wstring_t& strPath, vector<MAPFILE_ENTRY>& OutEntries)
{
    OutEntries.clear();

    FILE* pFile = { nullptr };
    if (0 != _wfopen_s(&pFile, strPath.c_str(), L"rb") || nullptr == pFile)
        return E_FAIL;

    uint32_t iNumObject = {};
    if (1 != fread(&iNumObject, sizeof(uint32_t), 1, pFile))
    {
        fclose(pFile);
        return E_FAIL;
    }

    OutEntries.reserve(iNumObject);
    for (uint32_t i = 0; i < iNumObject; ++i)
    {
        MAPFILE_ENTRY Entry = {};
        if (false == Read_String(pFile, Entry.strPrototypeTag) ||
            1 != fread(&Entry.vPosition, sizeof(float3_t), 1, pFile) ||
            1 != fread(&Entry.vQuaternion, sizeof(float4_t), 1, pFile) ||
            1 != fread(&Entry.vScale, sizeof(float3_t), 1, pFile) ||
            false == Read_String(pFile, Entry.strMeshPath))
        {
            fclose(pFile);
            return E_FAIL;                              // 형식이 깨진 파일
        }
        OutEntries.push_back(move(Entry));
    }

    fclose(pFile);
    return S_OK;
}

HRESULT CMapFile::Write(const wstring_t& strPath, const vector<MAPFILE_ENTRY>& Entries)
{
    FILE* pFile = { nullptr };
    if (0 != _wfopen_s(&pFile, strPath.c_str(), L"wb") || nullptr == pFile)
        return E_FAIL;

    uint32_t iNumObject = static_cast<uint32_t>(Entries.size());
    fwrite(&iNumObject, sizeof(uint32_t), 1, pFile);

    for (const auto& Entry : Entries)
    {
        Write_String(pFile, Entry.strPrototypeTag);
        fwrite(&Entry.vPosition, sizeof(float3_t), 1, pFile);
        fwrite(&Entry.vQuaternion, sizeof(float4_t), 1, pFile);
        fwrite(&Entry.vScale, sizeof(float3_t), 1, pFile);
        Write_String(pFile, Entry.strMeshPath);
    }

    fclose(pFile);
    return S_OK;
}
```

- 바이트 순서는 지금 `Save_Scene`과 **완전히 같다.** 기존 맵 파일, 유니티에서 뽑은 `_Scene.bin`도 그대로 읽힌다.
- `Read`는 실패하면 `E_FAIL`을 돌려주고 중간까지 읽은 것은 쓰지 않는다. 지금 `Load_Scene`은 파일이 없을 때 `pFile == nullptr`로 `fread`를 불러서 터진다.
- `iLength > MAX_PATH` 검사: 다른 형식의 파일을 잘못 넣었을 때 엄청 큰 값으로 `resize`해서 터지는 것을 막는다.
- `Write`는 **넘겨받은 개수 = 쓰는 개수**다. 지금 `Save_Scene`은 개수를 `Objects->size()`로 쓰고 `CMapObject`가 아니면 `continue`해서, 개수와 실제 객체 수가 달라질 수 있다 → 3단계에서 해결된다.

### 1-3. Collect_MeshPaths

```cpp
vector<wstring_t> CMapFile::Collect_MeshPaths(const vector<MAPFILE_ENTRY>& Entries)
{
    vector<wstring_t> MeshPaths;
    MeshPaths.reserve(Entries.size());
    for (const auto& Entry : Entries)
        if (false == Entry.strMeshPath.empty())
            MeshPaths.push_back(Normalize_AssetPath(Entry.strMeshPath));

    sort(MeshPaths.begin(), MeshPaths.end());
    MeshPaths.erase(unique(MeshPaths.begin(), MeshPaths.end()), MeshPaths.end());
    return MeshPaths;
}
```

- 배치가 339개여도 모델은 **종류 수만큼만** 남는다 (05 레벨 추출 씬 기준 123종).
- 저장된 경로는 이미 정규화돼 있지만, 손으로 만든 파일이 섞여도 되도록 한 번 더 `Normalize_AssetPath`를 거친다.

### 1-4. Register_Models / Is_StaticModel

```cpp
bool_t CMapFile::Is_StaticModel(const wstring_t& strFilePath)
{
    FILE* pFile = { nullptr };
    if (0 != _wfopen_s(&pFile, strFilePath.c_str(), L"rb") || nullptr == pFile)
        return false;

    char_t   szMagic[4] = {};
    uint32_t iVersion = {};
    uint32_t iType = {};
    const bool_t bRead =
        1 == fread(szMagic, sizeof(szMagic), 1, pFile) &&
        1 == fread(&iVersion, sizeof(uint32_t), 1, pFile) &&
        1 == fread(&iType, sizeof(uint32_t), 1, pFile);
    fclose(pFile);

    if (false == bRead || 0 != memcmp(szMagic, "DKMD", 4))
        return false;                                   // 모델 파일이 아님 (맵/씬 데이터 bin)
    return iType == ETOUI(MODEL::NONANIM);              // 장식은 정적 모델만
}

HRESULT CMapFile::Register_Models(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext,
                                  uint32_t iLevelIndex, const vector<wstring_t>& MeshPaths)
{
    uint32_t iNumLoaded = {}, iNumSkipped = {};

    for (const auto& strPath : MeshPaths)
    {
        const wstring_t strTag = Normalize_AssetPath(strPath);
        if (CGameInstance::Get().Has_Prototype(iLevelIndex, strTag))
            continue;                                   // 이미 등록됨 (수동 등록 / 다른 맵과 겹침)

        const wstring_t strFilePath = L"../../../Resource/" + strTag;
        if (false == Is_StaticModel(strFilePath))
        {
            ++iNumSkipped;
            continue;
        }

        // CModel::Create는 char 경로를 받는다 (내부에서 CP_ACP로 다시 wide 변환)
        char_t szPath[MAX_PATH] = {};
        WideCharToMultiByte(CP_ACP, 0, strFilePath.c_str(), -1, szPath, MAX_PATH, nullptr, nullptr);

        auto pModel = CModel::Create(pDevice, pContext, MODEL::NONANIM, szPath);
        if (nullptr == pModel)
        {
            ++iNumSkipped;
            continue;                                   // 하나 깨져도 로딩은 계속
        }

        if (FAILED(CGameInstance::Get().Add_Prototype(iLevelIndex, strTag, pModel)))
            return E_FAIL;
        ++iNumLoaded;
    }

#ifdef _DEBUG
    wchar_t szLog[128] = {};
    wsprintf(szLog, L"[CMapFile] 모델 등록 %u개, 건너뜀 %u개\n", iNumLoaded, iNumSkipped);
    OutputDebugString(szLog);
#endif
    return S_OK;
}
```

- **입력 경로는 정규화된 경로든 `../../../Resource/...` 경로든 상관없다.** 한 번 정규화해서 태그를 만들고, 그 태그로 파일 경로를 다시 만든다. 그래서 맵툴(폴더 탐색 경로)과 클라이언트(맵 파일 경로)가 같은 함수를 쓸 수 있다.
- **헤더 검사**: `CModel::Read_Header`와 같은 순서로 앞 12바이트만 읽는다. 폴더에 섞여 있는 `_Scene.bin`, `_Scene_Inactive.bin` 같은 데이터 파일은 첫 4바이트가 객체 개수라서 여기서 걸러진다.
- `Read_Header`는 넘겨받은 `eType`이 아니라 **파일의 type**으로 분기한다. 그래서 NONANIM 파일만 통과시켜야 `m_eType`과 실제 내용이 어긋나지 않는다.
- `Has_Prototype` 덕분에 같은 모델이 두 번 들어와도 `Add_Prototype`이 `E_FAIL`로 로딩 전체를 멈추지 않는다.
- 텍스처는 `CMaterial::Initialize`가 **모델 파일과 같은 폴더**에서 찾는다 (`_splitpath_s`로 드라이브+폴더를 떼서 파일 이름을 붙인다). 그래서 모델 경로만 있으면 텍스처도 따라온다.

### 1-5. Make_WorldMatrix

```cpp
matrix_t CMapFile::Make_WorldMatrix(const MAPFILE_ENTRY& Entry)
{
    return XMMatrixScaling(Entry.vScale.x, Entry.vScale.y, Entry.vScale.z)
         * XMMatrixRotationQuaternion(XMLoadFloat4(&Entry.vQuaternion))
         * XMMatrixTranslation(Entry.vPosition.x, Entry.vPosition.y, Entry.vPosition.z);
}
```

- `CMapObject::Apply_Transform`과 **같은 식**이다. 원하면 `Apply_Transform`도 이 함수를 쓰게 바꿔서 한 곳에서만 정하게 할 수 있다.

### 확인

- Engine 빌드 성공, `EngineSDK/Inc/MapFile.h` 복사 확인.

---

## 2단계. 맵툴 — 폴더 탐색으로 모델 등록

**목표**: `Loader_MapTool.cpp`의 모델 블록 11개를 지우고, **폴더 목록**에 적힌 폴더의 `.bin`을 자동으로 등록한다. 콤보(`g_Models`)는 원래 `Get_ModelTags`로 채우므로 따로 고칠 것이 없다.

### 탐색 범위 정하기 — 폴더 단위로만

- 등록할 모델은 **폴더로 고른다.** 폴더마다 "하위 폴더까지 볼지"만 정한다.
- 한 폴더 안에서 일부만 쓰고 싶으면, 쓸 모델을 **맵툴 전용 폴더**(예: `Resource/MapProps/`)로 옮기고 그 폴더를 목록에 넣는다. `MapProps/Furniture`, `MapProps/Street`처럼 하위 폴더로 나누면 나중에 에셋 브라우저의 폴더 트리로 그대로 쓸 수 있다.
- **옮길 때는 텍스처도 같은 폴더로 같이 옮긴다.** 텍스처를 모델과 같은 폴더에서 찾기 때문이다 (1-4).
- **이미 저장한 맵이 쓰는 모델은 옮기지 않는다.** 경로가 바뀌면 태그가 바뀌어서 그 객체들이 원형을 못 찾는다. 폴더 구성을 먼저 정하고 맵을 저장한다.
- `Resource` 전체는 넣지 않는다. `.bin`이 1800개가 넘고, 모델마다 텍스처까지 읽어서 로딩이 매우 길어진다.

### 수정 파일

| 파일 | 내용 |
|---|---|
| `MapTool/Public/Loader_MapTool.h` | `Register_ModelsInFolder` 추가 |
| `MapTool/Private/Loader_MapTool.cpp` | 폴더 목록, 함수 구현, 모델 블록 교체 |
| `MapTool/Private/Panel_Inspector.cpp` | (선택) 콤보 표시 이름 |

### 2-1. Loader_MapTool.h

```cpp
private:
	HRESULT Loading_For_MapToolLV();
	HRESULT Register_ModelsInFolder(const wstring_t& strFolder, bool_t bRecursive);
```

### 2-2. 폴더 목록 (Loader_MapTool.cpp 위쪽)

```cpp
#include "MapFile.h"
#include <filesystem>
namespace fs = std::filesystem;

namespace
{
    struct MODEL_FOLDER
    {
        const wchar_t* pPath;
        bool_t         bRecursive;   // 하위 폴더까지 볼지
    };

    // 맵툴에서 배치할 모델 폴더. 작업할 것만 넣는다.
    constexpr MODEL_FOLDER s_ModelFolders[] = {
        { L"../../../Resource/Mesh",                               true  },
        { L"../../../Resource/Levels/05_Base_SceneV2/Structures",  false },
        // { L"../../../Resource/MapProps",                        true  },  // 맵툴 전용 폴더를 만들면
        // { L"../../../Resource/Levels/31_Level_JLab_1/Structures", false }, // JLab 작업할 때
    };
}
```

- 레벨을 바꿀 때는 **이 표만** 고친다.

### 2-3. Register_ModelsInFolder

```cpp
HRESULT CLoader_MapTool::Register_ModelsInFolder(const wstring_t& strFolder, bool_t bRecursive)
{
    error_code ec;
    if (false == fs::is_directory(strFolder, ec))
        return S_OK;                                    // 목록에 있는데 폴더가 없으면 건너뜀

    vector<wstring_t> FilePaths;
    auto Collect = [&FilePaths](const fs::directory_entry& Entry)
    {
        if (false == Entry.is_regular_file())
            return;
        wstring_t strExt = Entry.path().extension().wstring();
        transform(strExt.begin(), strExt.end(), strExt.begin(), ::towlower);
        if (L".bin" == strExt)
            FilePaths.push_back(Entry.path().generic_wstring());
    };

    if (bRecursive)
        for (const auto& Entry : fs::recursive_directory_iterator(strFolder, ec))
            Collect(Entry);
    else
        for (const auto& Entry : fs::directory_iterator(strFolder, ec))
            Collect(Entry);

    return CMapFile::Register_Models(m_pDevice, m_pContext, ETOUI(LEVEL::MAPTOOL), FilePaths);
}
```

- 재귀/비재귀 이터레이터는 **타입이 달라서** 루프를 두 개 쓰고, 처리 부분은 람다로 뺀다.
- `error_code` 오버로드를 써서 권한 문제 같은 경우에 예외가 나지 않게 한다.
- 폴더에는 `.fbx`, `.png`도 같이 있어서 확장자로 먼저 거르고, 모델인지 여부는 `Register_Models` 안의 헤더 검사가 다시 거른다.
- 실제 등록은 **클라이언트와 같은 `CMapFile::Register_Models`**를 쓴다.

### 2-4. Loading_For_MapToolLV — 모델 부분 교체

`matrix_t PreTransformMatrix = ...`부터 `Proto::Model_Weapon_Axe` 블록까지(모델 11개)를 지우고 아래로 바꾼다. 지형 `CVIBuffer_Terrain`과 `VIBuffer_Cube`는 모델이 아니므로 그대로 둔다.

```cpp
    lstrcpy(m_szLoadingText, TEXT("모델을 준비중입니다."));

    // ... 지형 VIBuffer, VIBuffer_Cube 등록 (그대로) ...

    for (const auto& Folder : s_ModelFolders)
        if (FAILED(Register_ModelsInFolder(Folder.pPath, Folder.bRecursive)))
            return E_FAIL;

    lstrcpy(m_szLoadingText, TEXT("셰이더를 준비중입니다."));
```

- 지금 로더에서 무기 4종의 태그(`Proto::Model_Weapon_*` = `mesh/weapons/...`)는 실제 파일 경로(`prefabs/weapons/...`)와 다르다. 자동 등록은 태그를 경로에서 만들기 때문에 이런 일이 생기지 않는다. 무기가 장식으로 필요하면 `Prefabs/Weapons` 폴더를 목록에 넣는다.
- `Client_Tags.h`의 `Proto::Model_*` 상수는 **클라이언트 코드가 쓰므로 지우지 않는다.**

### 2-5. (선택) 콤보 표시 이름 — Panel_Inspector.cpp

`Structures` 폴더끼리 파일 이름이 같은 모델이 많다 (예: 05와 06 둘 다 `Basket.bin`). 콤보에 파일 이름만 보이면 구분할 수 없으므로 **부모 폴더/파일 이름**으로 보여 준다.

```cpp
#include <filesystem>
namespace fs = std::filesystem;

HRESULT CPanel_Inspector::Initialize()
{
    auto ModelTags = CGameInstance::Get().Get_ModelTags(ETOUI(LEVEL::MAPTOOL));
    for (auto& ModelTag : ModelTags)
    {
        // "levels/05_base_scenev2/structures/basket.bin" → "structures/basket"
        fs::path Path(ModelTag);
        wstring_t strDisplay = Path.parent_path().filename().wstring() + L"/" + Path.stem().wstring();
        g_Models.push_back({ To_UTF8(strDisplay), ModelTag });
    }
    return S_OK;
}
```

- 보이는 이름만 바뀌고 태그(저장되는 값)는 그대로다.
- 원형 저장소가 `map`이라 `Get_ModelTags`는 **경로 순서**로 나온다. 같은 폴더끼리 모여 있다.

### 확인

1. 실행 → 로딩이 끝나고 VS 출력 창에 `[CMapFile] 모델 등록 N개, 건너뜀 M개`가 나온다.
2. Inspector **Model** 콤보와 브러시 **BrushModels** 콤보에 폴더의 모델이 보인다.
3. 아무 모델이나 골라 배치 → 텍스처까지 정상이다.

---

## 3단계. 맵툴 — Save / Load를 CMapFile로

**목표**: 맵툴의 저장/불러오기가 `CMapFile`을 쓰게 한다. 형식은 그대로이고, **개수 불일치 문제**와 **파일 없음 문제**가 같이 해결된다.

### 수정 파일

`MapTool/Private/EditorUI.cpp`

### 3-1. Save_Scene

```cpp
HRESULT CEditorUI::Save_Scene(const wstring& strPath)
{
    auto Objects = CGameInstance::Get().Get_GameObjects(ETOUI(LEVEL::MAPTOOL), TEXT("Layer_Map"));
    if (nullptr == Objects)
        return E_FAIL;

    vector<MAPFILE_ENTRY> Entries;
    Entries.reserve(Objects->size());
    for (auto& [Tag, pObj] : *Objects)
    {
        auto pMapObj = dynamic_pointer_cast<CMapObject>(pObj);
        if (nullptr == pMapObj || pMapObj->Is_Dead())
            continue;

        MAPFILE_ENTRY Entry = {};
        Entry.strPrototypeTag = pMapObj->Get_PrototypeTag();
        Entry.vPosition       = pMapObj->Get_Position();
        Entry.vQuaternion     = pMapObj->Get_Quaternion();
        Entry.vScale          = pMapObj->Get_Scale();
        Entry.strMeshPath     = pMapObj->Get_MeshPath();
        Entries.push_back(move(Entry));
    }
    return CMapFile::Write(strPath, Entries);
}
```

- 먼저 목록을 모으고 마지막에 한 번에 쓴다. 그래서 **개수 = 실제로 쓴 객체 수**가 된다.
- `Is_Dead()`인 객체도 뺀다. 지우개 브러시로 `Set_Dead`한 객체가 다음 프레임 전에 저장되는 경우를 막는다.

### 3-2. Load_Scene

```cpp
HRESULT CEditorUI::Load_Scene(const wstring& strPath)
{
    vector<MAPFILE_ENTRY> Entries;
    if (FAILED(CMapFile::Read(strPath, Entries)))
        return E_FAIL;                                  // 파일 없음 / 형식 깨짐 → 지금 씬 유지

    Reset_Scene();

    for (const auto& Entry : Entries)
    {
        CStaticProp::STATICPROP_DESC Desc = {};
        Desc.strPrototypeTag = Entry.strPrototypeTag;
        Desc.vPosition       = Entry.vPosition;
        Desc.vQuaternion     = Entry.vQuaternion;
        Desc.vScale          = Entry.vScale;
        Desc.strMeshPath     = Entry.strMeshPath;
        Desc.iLevelIndex     = ETOUI(LEVEL::MAPTOOL);
        Desc.bEditorMode     = true;

        // ... 이하 이름 만들기, Add_GameObject, Select는 지금 코드 그대로 ...
    }
    return S_OK;
}
```

- **파일을 다 읽은 다음에 `Reset_Scene`**을 부른다. 지금은 먼저 지우고 읽어서, 파일이 없으면 작업하던 씬만 날아간다.
- 탐색 폴더에 없는 모델을 쓰는 맵을 열면 그 객체는 `Change_Model`에서 실패한다. 필요하면 `Reset_Scene` 앞에 `CMapFile::Register_Models(..., MAPTOOL, CMapFile::Collect_MeshPaths(Entries))`를 넣어 **맵이 쓰는 모델을 그 자리에서 등록**할 수 있다 (메인 스레드에서 잠깐 멈추지만 툴이라 괜찮다). 이때 디바이스는 `CLevel_MapTool`이 가진 것을 `CEditorUI`에 넘겨 둔다.

### 확인

1. 배치 → Save → 툴 재시작 → Open → 같은 위치, 같은 모델로 나온다.
2. 없는 경로로 Open → 실패하고 지금 씬은 그대로 남는다.

---

## 4단계. 클라이언트 — 레벨별 맵 파일 표

**목표**: "이 레벨은 어떤 맵 파일을 쓰나"를 **한 곳**에 적는다. 로더(원형 등록)와 레벨(객체 생성)이 같은 경로를 써야 하므로 따로 적으면 언젠가 어긋난다.

### 수정 파일

`Client/Public/Client_MapFiles.h` (새 파일) — 또는 `Client_Defines.h` 아래쪽

```cpp
#pragma once
#include "Client_Defines.h"

NS_BEGIN(Client)

// 레벨 → 맵툴에서 저장한 맵 파일. 맵이 없는 레벨은 nullptr
inline const wchar_t* Get_MapFilePath(LEVEL eLevel)
{
    switch (eLevel)
    {
    case LEVEL::BASE:     return L"../../../Resource/SceneData/Base.map";
    case LEVEL::ZEROZONE: return L"../../../Resource/SceneData/exData.bin";
    default:              return nullptr;
    }
}

NS_END
```

- 레벨에 맵을 하나 더 붙이려면 **여기 한 줄만** 추가한다.
- 파일 이름은 예시다. 맵툴에서 저장한 실제 경로로 맞춘다.

---

## 5단계. 클라이언트 — 로더가 맵 파일로 모델 자동 등록

**목표**: 맵툴에서 무엇을 배치했든, 로더가 맵 파일을 읽어서 **필요한 모델만** 자동으로 등록한다. 앞으로 장식 모델 때문에 로더 코드를 고칠 일이 없다.

### 수정 파일

`Client/Private/Loader.cpp`

### 5-1. Loading — 레벨별 로딩 뒤에 공통으로

```cpp
#include "Client_MapFiles.h"
#include "MapFile.h"

HRESULT CLoader::Loading()
{
    EnterCriticalSection(&m_CriticalSection);
    CoInitializeEx(nullptr, 0);

    HRESULT hr = {};
    switch (m_eNextLevelID)
    {
    case LEVEL::LOGO:     hr = Loading_For_LogoLV();     break;   // (지금 코드 그대로)
    case LEVEL::BASE:     hr = Loading_For_BaseLV();     break;
    case LEVEL::ZEROZONE: hr = Loading_For_ZeroZoneLV(); break;
    }

    // 맵툴 맵 파일이 있는 레벨이면, 거기 적힌 장식 모델을 자동 등록
    if (SUCCEEDED(hr))
        hr = Loading_MapModels();

    CoUninitialize();
    LeaveCriticalSection(&m_CriticalSection);
    return hr;
}

HRESULT CLoader::Loading_MapModels()
{
    const wchar_t* pMapPath = Get_MapFilePath(m_eNextLevelID);
    if (nullptr == pMapPath)
        return S_OK;                                    // 맵이 없는 레벨

    lstrcpy(m_szLoadingText, TEXT("맵 장식을 준비중입니다."));

    vector<MAPFILE_ENTRY> Entries;
    if (FAILED(CMapFile::Read(pMapPath, Entries)))
        return E_FAIL;

    return CMapFile::Register_Models(m_pDevice, m_pContext, ETOUI(m_eNextLevelID),
                                     CMapFile::Collect_MeshPaths(Entries));
}
```

- **레벨별 수동 등록 뒤에** 부른다. 지형(`Model_BaseTerrain1`), 허수아비처럼 코드가 직접 쓰는 모델은 지금처럼 수동으로 등록한다. 같은 모델이 맵에도 있으면 `Has_Prototype`이 건너뛴다. 순서를 반대로 하면 수동 `Add_Prototype`이 중복으로 `E_FAIL`을 내고 로딩이 멈춘다.
- `CoInitializeEx` 뒤에 있어야 한다. 모델 텍스처(png)를 WIC로 읽기 때문이다.
- 실패할 때도 `CoUninitialize` / `LeaveCriticalSection`이 불리도록 `return`을 맨 아래로 모았다. (지금 코드는 실패하면 바로 `return E_FAIL`이라 둘 다 빠진다.)
- `Obj_StaticProp` 원형은 지금처럼 레벨별로 등록한다. 인스턴싱(7단계)을 쓰면 `Obj_StaticPropInstance` 원형도 같이 등록한다.

### 5-2. 로딩 시간

- 늘어나는 것은 맵 파일을 한 번 더 읽는 것뿐이다. 맵 파일은 05 추출 씬이 약 72KB, 가장 큰 JLab_1도 약 1.4MB라서 수 ms 수준이다.
- 시간은 대부분 **모델과 텍스처를 읽는 데** 든다. 이건 손으로 등록할 때와 같고, `Collect_MeshPaths`가 중복을 지워서 종류 수만큼만 읽는다.

### 확인

1. BASE 레벨로 들어갈 때 VS 출력 창에 `[CMapFile] 모델 등록 N개` — N이 맵에서 쓴 모델 종류 수와 같다.
2. 맵툴에서 새 모델을 하나 배치하고 저장 → 클라이언트 코드는 고치지 않고 실행 → 그 모델이 보인다. **이게 이번 작업의 완료 기준이다.**

---

## 6단계. 클라이언트 — CLevel::Load_Scene 정리

**목표**: `CLevel::Load_Scene`도 `CMapFile::Read`를 쓰게 해서 형식 해석을 한 곳으로 모은다. 레벨은 4단계 표로 경로를 받는다.

### 6-1. Engine/Private/Level.cpp

```cpp
#include "MapFile.h"

HRESULT CLevel::Load_Scene(const wstring& strPath, uint32_t iLevelIndex, wstring_t strLayerTag)
{
    vector<MAPFILE_ENTRY> Entries;
    if (FAILED(CMapFile::Read(strPath, Entries)))
        return E_FAIL;

    for (uint32_t i = 0; i < static_cast<uint32_t>(Entries.size()); ++i)
    {
        if (FAILED(Spawn_StaticProp(Entries[i], iLevelIndex, strLayerTag, L"Prop_" + to_wstring(i))))
            return E_FAIL;
    }
    return S_OK;
}

HRESULT CLevel::Spawn_StaticProp(const MAPFILE_ENTRY& Entry, uint32_t iLevelIndex,
                                 const wstring_t& strLayerTag, const wstring_t& strObjTag)
{
    CStaticProp::STATICPROP_DESC Desc = {};
    Desc.strPrototypeTag = Entry.strPrototypeTag;
    Desc.vPosition       = Entry.vPosition;
    Desc.vQuaternion     = Entry.vQuaternion;
    Desc.vScale          = Entry.vScale;
    Desc.strMeshPath     = Entry.strMeshPath;
    Desc.iLevelIndex     = iLevelIndex;
    Desc.bEditorMode     = false;

    return CGameInstance::Get().Add_GameObject(iLevelIndex, Desc.strPrototypeTag,
                                               iLevelIndex, strLayerTag, strObjTag, &Desc);
}
```

- `Spawn_StaticProp`은 `Level.h`에 `protected`로 선언한다. 8단계에서 인스턴싱하지 않는 객체를 만들 때 다시 쓴다.

### 6-2. 레벨에서 부르기

```cpp
// Level_ZeroZone.cpp
if (FAILED(Load_Scene(Get_MapFilePath(LEVEL::ZEROZONE), ETOUI(LEVEL::ZEROZONE), TEXT("Layer_GameObject"))))
    return E_FAIL;
```

- 경로를 문자열로 직접 쓰지 않고 4단계 표에서 가져온다. 로더가 등록한 맵과 레벨이 여는 맵이 **항상 같다.**

---

## 7단계. 인스턴싱 — CStaticProp_Instance

**목표**: 모델 하나 + 월드 행렬 여러 개를 받아서 `DrawIndexedInstanced` 한 번으로 그리는 객체. 지금 `CTree_Instance`가 쓰는 방식(인스턴스 정점 버퍼에 `float4x4` 월드 행렬, `VS_MAIN_MODEL_INST`, `CModel::Render_Instanced`)을 그대로 쓰고, 위치를 랜덤이 아니라 **맵 파일에서** 받는다.

### 이미 있는 것 (새로 만들 필요 없음)

| 항목 | 위치 |
|---|---|
| 인스턴스 입력 레이아웃 `VTXMESH_INSTANCE` (슬롯 1에 `WORLD` 0~3) | `Engine/Public/Engine_Struct.h` |
| `VS_MAIN_MODEL_INST` (`row_major float4x4 matWorld : WORLD`) | `Client/Bin/Shader/Model_VertexShader.hlsl` |
| `Proto::VS_MODEL_INSTANCE` 원형 (STATIC 레벨) | `Client/Private/MainApp.cpp` |
| `CModel::Render_Instanced` → `CMesh::Render_Instanced` | Engine |
| `Is_BoxInFrustum(로컬 박스, 월드 행렬)` | `CGameObject` |

### 수정 파일

| 파일 | 내용 |
|---|---|
| `Engine/Public/StaticProp_Instance.h` | 새 파일 |
| `Engine/Private/StaticProp_Instance.cpp` | 새 파일 |
| `Client/Public/Client_Tags.h` | `Proto::Obj_StaticPropInstance` 태그 |
| `Client/Private/Loader.cpp` | 맵이 있는 레벨에 `Obj_StaticPropInstance` 원형 등록 |

### 7-1. StaticProp_Instance.h

```cpp
#pragma once
#include "GameObject.h"

NS_BEGIN(Engine)
class ENGINE_DLL CStaticProp_Instance final : public CGameObject
{
public:
    typedef struct tagStaticPropInstanceDesc : public GAMEOBJECT_DESC
    {
        uint32_t           iLevelIndex = {};   // 모델 원형을 찾을 레벨
        wstring_t          strMeshPath = {};   // 정규화된 경로 = 모델 원형 태그
        vector<float4x4_t> WorldMats;          // 인스턴스마다 월드 행렬
    }STATICPROP_INSTANCE_DESC;

private:
    CStaticProp_Instance(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
public:
    ~CStaticProp_Instance() = default;

public:
    virtual HRESULT Initialize_Prototype() override;
    virtual HRESULT Initialize(void* pArg) override;
    virtual void    Late_Update(f32_t fDeltaTime) override;
    virtual HRESULT Render() override;

    uint32_t        Get_NumInstances() const { return static_cast<uint32_t>(m_WorldMats.size()); }

private:
    HRESULT Ready_Components(uint32_t iLevelIndex, const wstring_t& strMeshPath);
    HRESULT Ready_InstanceBuffer();
    void    Cull_Instances();

private:
    shared_ptr<CModel>          m_pModelCom;
    shared_ptr<CVertexShader>   m_pVS;
    shared_ptr<CPixelShader>    m_pPS;

    vector<float4x4_t>          m_WorldMats;
    ComPtr<ID3D11Buffer>        m_pInstanceVB;
    uint32_t                    m_iVisibleCnt = {};

public:
    static shared_ptr<CStaticProp_Instance> Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
    virtual shared_ptr<CPrototype> Clone(void* pArg) override;
};
NS_END
```

- `GAMEOBJECT_DESC`에는 `iLevelIndex`가 없으므로 DESC에 직접 둔다 (`MAPOBJECT_DESC`와 같은 방식).
- `CMapObject`를 상속하지 않는다. 위치/회전/크기 **하나**를 갖는 클래스가 아니기 때문이다. 객체 자체의 Transform은 쓰지 않는다 (단위 행렬).

### 7-2. Initialize / Ready_Components

```cpp
HRESULT CStaticProp_Instance::Initialize(void* pArg)
{
    if (nullptr == pArg)
        return E_FAIL;
    auto pDesc = static_cast<STATICPROP_INSTANCE_DESC*>(pArg);

    if (FAILED(__super::Initialize(pArg)))
        return E_FAIL;

    m_WorldMats = pDesc->WorldMats;
    if (m_WorldMats.empty())
        return E_FAIL;

    if (FAILED(Ready_Components(pDesc->iLevelIndex, pDesc->strMeshPath)))
        return E_FAIL;
    if (FAILED(Ready_InstanceBuffer()))
        return E_FAIL;
    return S_OK;
}

HRESULT CStaticProp_Instance::Ready_Components(uint32_t iLevelIndex, const wstring_t& strMeshPath)
{
    if (FAILED(__super::Add_Component(iLevelIndex, Normalize_AssetPath(strMeshPath),
        TEXT("Com_Model"), m_pModelCom)))
        return E_FAIL;

    // CStaticProp과 같이 STATIC(0) 레벨의 셰이더 원형을 문자열 태그로 찾는다 (Engine은 Client_Tags를 모름)
    if (FAILED(__super::Add_Component(0, L"Prototype_Component_VS_MODEL_INSTANCE",
        TEXT("Com_VS"), m_pVS)))
        return E_FAIL;
    if (FAILED(__super::Add_Component(0, L"Prototype_Component_PS_MODEL",
        TEXT("Com_PS"), m_pPS)))
        return E_FAIL;
    return S_OK;
}
```

- 모델 원형 태그는 `CStaticProp::Change_Model`과 같이 **정규화된 메시 경로**다. 5단계 로더가 이미 등록해 두었다.
- 픽셀 셰이더는 `CStaticProp`과 같은 `PS_MODEL`을 쓴다. `Model_PixelShader.hlsl`은 b0(월드 행렬)을 읽지 않으므로 상수 버퍼를 따로 묶지 않아도 된다 (`CTree_Instance`와 같다).

### 7-3. Ready_InstanceBuffer

```cpp
HRESULT CStaticProp_Instance::Ready_InstanceBuffer()
{
    D3D11_BUFFER_DESC Desc = {};
    Desc.ByteWidth      = static_cast<uint32_t>(sizeof(float4x4_t) * m_WorldMats.size());
    Desc.Usage          = D3D11_USAGE_DYNAMIC;
    Desc.BindFlags      = D3D11_BIND_VERTEX_BUFFER;
    Desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    return m_pDevice->CreateBuffer(&Desc, nullptr, &m_pInstanceVB);
}
```

- 크기는 **인스턴스 전체 개수**로 잡는다. 컬링 후 보이는 것만 앞쪽부터 채우므로 넘칠 일이 없다.
- `DYNAMIC` + `WRITE_DISCARD`로 매 프레임 보이는 것만 다시 쓴다 (`CTree_Instance`와 같다).

### 7-4. Late_Update / Cull_Instances

```cpp
void CStaticProp_Instance::Late_Update(f32_t fDeltaTime)
{
    __super::Late_Update(fDeltaTime);

    Cull_Instances();
    if (m_iVisibleCnt > 0)
        CGameInstance::Get().Add_RenderGroup(RENDERID::NONALPHA, dynamic_pointer_cast<CGameObject>(shared_from_this()));
}

void CStaticProp_Instance::Cull_Instances()
{
    D3D11_MAPPED_SUBRESOURCE tMapped = {};
    if (FAILED(m_pContext->Map(m_pInstanceVB.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &tMapped)))
        return;

    const vector_t vCam = CGameInstance::Get().Get_CamPosition();
    auto pDst = reinterpret_cast<float4x4_t*>(tMapped.pData);
    m_iVisibleCnt = 0;

    for (const auto& WorldMat : m_WorldMats)
    {
        const matrix_t matWorld = XMLoadFloat4x4(&WorldMat);

        // CStaticProp과 같은 거리 컬링 (100m)
        if (XMVectorGetX(XMVector3LengthSq(matWorld.r[3] - vCam)) > 100.f * 100.f)
            continue;
        if (false == Is_BoxInFrustum(m_pModelCom->GetBoundingBox(), matWorld))
            continue;

        pDst[m_iVisibleCnt++] = WorldMat;
    }
    m_pContext->Unmap(m_pInstanceVB.Get(), 0);
}
```

- **컬링 기준을 `CStaticProp`과 똑같이** 맞춘다 (거리 100m + 절두체). 다르면 인스턴싱한 장식만 먼저 사라지거나 늦게 사라진다.
- 인스턴스가 수천 개가 되면 이 반복문이 CPU 비용이 된다. 그때는 월드 박스를 미리 계산해 두거나, 공간을 격자로 나눠서 묶는다 → [9. 주의와 남은 작업](#9-주의와-남은-작업)

### 7-5. Render

```cpp
HRESULT CStaticProp_Instance::Render()
{
    if (FAILED(m_pVS->Begin()))
        return E_FAIL;
    if (FAILED(m_pPS->Begin()))
        return E_FAIL;

    const uint32_t iNumMeshes = m_pModelCom->Get_NumMeshes();
    for (uint32_t i = 0; i < iNumMeshes; ++i)
    {
        if (FAILED(m_pModelCom->Bind_Material(i, ModelFile::TEXTURE_TYPE::DIFFUSE, 0, 0)))
            return E_FAIL;
        if (FAILED(m_pModelCom->Render_Instanced(i, m_pInstanceVB.Get(), sizeof(float4x4_t), m_iVisibleCnt)))
            return E_FAIL;
    }
    return S_OK;
}
```

- 드로우콜이 **인스턴스 수 × 메시 수 → 메시 수**로 줄어든다.
- 행렬은 `XMStoreFloat4x4`로 저장한 그대로 넣는다. 셰이더 입력이 `row_major`이고 `mul(pos, matWorld)`라서 전치하지 않는다 (`CTree_Instance`와 같다).

### 7-6. Create / Clone

`CTree_Instance`와 같은 형태로 만든다 (`Initialize_Prototype` → `__super`만, `Clone`은 복사 생성 후 `Initialize(pArg)`).

### 7-7. 원형 등록 (클라이언트)

```cpp
// Client_Tags.h
inline constexpr const wchar_t* Obj_StaticPropInstance = L"Prototype_GameObject_StaticPropInstance";

// Loader.cpp — Obj_StaticProp을 등록하는 레벨마다
if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_StaticPropInstance,
    CStaticProp_Instance::Create(m_pDevice, m_pContext))))
    return E_FAIL;
```

- 8단계의 `CLevel`(Engine)은 이 태그를 문자열로 쓴다. Engine은 `Client_Tags.h`를 모르기 때문에, **두 곳의 문자열이 같아야 한다.** `Obj_StaticProp`도 지금 같은 방식이다.

---

## 8단계. 인스턴싱 — 같은 모델끼리 묶어서 생성

**목표**: 맵 파일을 읽어서 **같은 메시 경로**를 쓰는 `CStaticProp` 항목을 모은다. 일정 개수 이상이면 `CStaticProp_Instance` 하나로, 적으면 지금처럼 `CStaticProp`으로 만든다.

### 8-1. CLevel::Load_Scene_Instanced

`Level.h`에 선언을 추가하고 `Level.cpp`에 구현한다.

```cpp
// Level.h
virtual HRESULT Load_Scene_Instanced(const wstring& strPath, uint32_t iLevelIndex,
                                     const wstring_t& strLayerTag, uint32_t iMinInstances = 2);
```

```cpp
// Level.cpp
#include "StaticProp_Instance.h"

HRESULT CLevel::Load_Scene_Instanced(const wstring& strPath, uint32_t iLevelIndex,
                                     const wstring_t& strLayerTag, uint32_t iMinInstances)
{
    vector<MAPFILE_ENTRY> Entries;
    if (FAILED(CMapFile::Read(strPath, Entries)))
        return E_FAIL;

    // 1) StaticProp만 메시 경로로 묶는다. 다른 종류는 묶지 않고 바로 생성
    map<wstring_t, vector<const MAPFILE_ENTRY*>> Groups;
    uint32_t iPropIndex = {};
    for (const auto& Entry : Entries)
    {
        if (L"Prototype_GameObject_StaticProp" == Entry.strPrototypeTag)
            Groups[Normalize_AssetPath(Entry.strMeshPath)].push_back(&Entry);
        else if (FAILED(Spawn_StaticProp(Entry, iLevelIndex, strLayerTag, L"Prop_" + to_wstring(iPropIndex++))))
            return E_FAIL;
    }

    // 2) 묶음마다 인스턴싱 객체 하나, 또는 하나씩
    uint32_t iGroupIndex = {};
    for (const auto& [strMeshPath, Group] : Groups)
    {
        if (Group.size() < iMinInstances)
        {
            for (const auto pEntry : Group)
                if (FAILED(Spawn_StaticProp(*pEntry, iLevelIndex, strLayerTag, L"Prop_" + to_wstring(iPropIndex++))))
                    return E_FAIL;
            continue;
        }

        CStaticProp_Instance::STATICPROP_INSTANCE_DESC Desc = {};
        Desc.iLevelIndex = iLevelIndex;
        Desc.strMeshPath = strMeshPath;
        Desc.WorldMats.reserve(Group.size());
        for (const auto pEntry : Group)
        {
            float4x4_t WorldMat = {};
            XMStoreFloat4x4(&WorldMat, CMapFile::Make_WorldMatrix(*pEntry));
            Desc.WorldMats.push_back(WorldMat);
        }

        if (FAILED(CGameInstance::Get().Add_GameObject(iLevelIndex, L"Prototype_GameObject_StaticPropInstance",
            iLevelIndex, strLayerTag, L"PropInst_" + to_wstring(iGroupIndex++), &Desc)))
            return E_FAIL;
    }
    return S_OK;
}
```

- **프로토타입 태그가 `StaticProp`인 것만** 묶는다. 나중에 맵 파일에 다른 종류(상호작용 오브젝트 등)가 들어와도 그것들은 지금처럼 하나씩 만들어진다.
- 묶는 키는 `Normalize_AssetPath(메시 경로)` = 모델 원형 태그다. 대소문자나 구분자가 달라도 같은 모델이면 같은 묶음이 된다.
- 월드 행렬은 `CMapFile::Make_WorldMatrix`로 만든다. `CStaticProp`이 쓰는 `CMapObject::Apply_Transform`과 같은 식이라 **인스턴싱해도 위치가 바뀌지 않는다.**
- `iMinInstances = 2`: 하나뿐인 모델은 인스턴싱해도 이득이 없고 버퍼만 하나 더 생긴다. 값은 나중에 프로파일링하며 조정한다.

### 8-2. 레벨에서 부르기

```cpp
// Level_Base.cpp
if (FAILED(Load_Scene_Instanced(Get_MapFilePath(LEVEL::BASE), ETOUI(LEVEL::BASE), TEXT("Layer_GameObject"))))
    return E_FAIL;
```

- `Load_Scene` ↔ `Load_Scene_Instanced`는 **한 줄만 바꿔서** 비교할 수 있다. 화면이 같은지, 프레임이 얼마나 오르는지 둘을 번갈아 확인한다.

### 확인

1. `Load_Scene`과 `Load_Scene_Instanced`로 각각 실행 → **배치가 똑같이** 보인다 (위치, 회전, 크기).
2. 카메라를 돌려서 화면 가장자리, 100m 근처에서 장식이 사라지는 시점이 둘이 같다.
3. 드로우콜이 줄어든다 (RenderDoc이나 PIX로 `DrawIndexedInstanced` 개수 확인).
4. 크기가 축마다 다른(비균등 스케일) 장식의 조명이 이상하지 않은지 확인한다 → 9번 첫 항목.

---

## 9. 주의와 남은 작업

### 인스턴싱 쪽

- **법선과 비균등 스케일**: `VS_MAIN_MODEL_INST`는 법선을 `mul(vNormal, (float3x3)matWorld)`로 바꾼다. `CStaticProp`은 상수 버퍼에 **월드 역전치 행렬**(`mat_WorldInvTranspose`)을 넣어서 쓴다. 크기가 x, y, z 모두 같으면 결과가 같지만, 축마다 다르면(유니티 추출 데이터에 자주 있다) 인스턴싱한 장식만 조명이 틀어진다. 해결 방법은 둘 중 하나다.
  1. 인스턴스 데이터에 역전치 행렬(또는 3×3)을 추가한다. 입력 레이아웃(`VTXMESH_INSTANCE`), 셰이더, 버퍼 stride를 같이 바꾼다.
  2. 비균등 스케일인 항목은 묶지 않고 `CStaticProp`으로 만든다 (8-1의 묶는 조건에 추가). 가장 간단하다.
- **충돌/피킹**: `CStaticProp`은 지금 콜라이더가 없다. 장식에 충돌이 필요해지면 인스턴싱 객체는 **인스턴스마다 박스 배열**을 따로 가져야 한다. 렌더링과 충돌은 따로 생각한다.
- **그림자**: `CTree_Instance`처럼 그림자용 행렬 배열과 버퍼를 하나 더 두면 같은 구조로 붙일 수 있다. 지금은 넣지 않았다.
- **컬링 비용**: 묶음 하나에 인스턴스가 수천 개면 매 프레임 반복문이 무거워진다. 월드 박스를 `Initialize`에서 미리 계산하거나, 공간 격자별로 묶음을 나눈다 (묶는 키를 `메시 경로 + 격자 번호`로).

### 자동 등록 쪽

- **수동 등록과의 순서**: 클라이언트 로더에서 맵 모델 자동 등록은 **반드시 레벨별 수동 등록 뒤**에 한다 (5-1).
- **모델 경로를 옮기면 태그가 바뀐다**: 맵 파일에 경로가 저장되므로, 이미 저장한 맵이 쓰는 모델 폴더는 옮기지 않는다. 옮겨야 하면 맵툴에서 열어서 모델을 다시 지정하고 저장한다.
- **`CModel::Create` 실패 시 MSG_BOX**: 헤더 검사로 대부분 막지만, 깨진 모델 파일이 있으면 엔진에서 메시지 창이 뜬다. 등록 개수가 많아지면 엔진 쪽 `MSG_BOX`를 `OutputDebugString`으로 바꾸는 것을 고려한다.
- **텍스처 중복**: 여러 모델이 같은 텍스처를 쓸 때 모델마다 따로 읽는다면 메모리가 늘어난다. 장식이 많아지면 텍스처도 경로 태그로 공유하는지 확인한다.
- **맵툴 `g_Models` 재진입**: `inline` 전역이라 맵툴 레벨을 다시 만들면 목록이 두 번 쌓인다. 지금은 레벨이 한 번뿐이라 문제없다.

### 작업 순서 요약

| 순서 | 단계 | 끝나면 되는 것 |
|---|---|---|
| 1 | 1단계 `CMapFile` | 공용 함수 준비 (Engine 빌드) |
| 2 | 2단계 맵툴 폴더 탐색 | 폴더에 모델을 넣으면 콤보에 나온다 |
| 3 | 3단계 맵툴 Save/Load | 저장 개수 문제, 파일 없음 문제 해결 |
| 4 | 4~6단계 클라이언트 | **맵툴에서 배치한 것이 클라이언트 코드 수정 없이 나온다** |
| 5 | 7~8단계 인스턴싱 | 같은 모델 장식을 한 번에 그린다 |
