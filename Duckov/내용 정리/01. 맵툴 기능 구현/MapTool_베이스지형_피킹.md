# 베이스 지형(모델) 피킹으로 객체 배치하기

> 지금 맵툴의 지형 피킹은 **높이맵 지형 `CHill` 전용**이다. 베이스 지형은 높이맵이 아니라 **모델**(`Levels/05_Base_SceneV2/05_Base_SceneV2.bin`, 메시 101개 / 삼각형 약 9.6만 개)이라 그대로는 피킹이 안 된다.
> 이 문서는 지형이 `CHill`이든 모델이든 **같은 함수 하나(`Raycast`)로 피킹**하도록 바꾸는 방법을 정리한다.
>
> 각 단계는 **목표 → 수정 파일 → 코드 → 확인 → 주의** 순서다.

---

## 목차

- [0. 지금 막히는 곳](#0-지금-막히는-곳)
- [1단계. Engine — CMesh가 피킹용 정점/인덱스를 남긴다](#1단계-engine--cmesh가-피킹용-정점인덱스를-남긴다)
- [2단계. Engine — CModel::Raycast](#2단계-engine--cmodelraycast)
- [3단계. Engine — CGameObject::Raycast (공통 인터페이스)](#3단계-engine--cgameobjectraycast-공통-인터페이스)
- [4단계. Client — CHill, CBase_Terrain1이 Raycast 구현](#4단계-client--chill-cbase_terrain1이-raycast-구현)
- [5단계. 맵툴 — Panel_Scene 피킹을 Raycast 하나로](#5단계-맵툴--panel_scene-피킹을-raycast-하나로)
- [6단계. 맵툴 — 베이스 지형 원형 등록](#6단계-맵툴--베이스-지형-원형-등록)
- [7단계. 맵툴 — Hierarchy에서 베이스 지형 만들기](#7단계-맵툴--hierarchy에서-베이스-지형-만들기)
- [8. 최종 확인과 주의](#8-최종-확인과-주의)

---

## 0. 지금 막히는 곳

| 위치 | 문제 |
|---|---|
| `Panel_Scene::PickTerrain`, `Panel_Scene::Brush` | `dynamic_pointer_cast<CHill>(pTerrain)->Get_Vertices()`를 쓴다. 지형이 `CHill`이 아니면 `nullptr`을 역참조해서 터진다. 삼각형 반복문도 두 군데에 복사돼 있다 |
| `CMesh::Initialize_Prototype_NonAnimMesh` | 정점/인덱스를 지역 `shared_ptr` 배열로 읽고 GPU 버퍼를 만든 뒤 **버린다.** CPU에서 삼각형 검사할 데이터가 없다 |
| `Loader_MapTool` | 베이스 지형 모델 원형과 `CBase_Terrain1` 객체 원형을 등록하지 않는다 |
| `s_Placeables`, `Panel_Hierarchy` | 지형은 `CHill`만 만들 수 있다 |

### 바뀐 뒤 흐름

```
Panel_Scene (우클릭 / 브러시)
 └ Pick_TerrainPos(광선)
     └ Layer_Terrain의 "Terrain" 객체 → pTerrain->Raycast(광선)   ← 지형 종류를 모른다
          ├ CHill          : 높이맵 삼각형 검사 (지금 코드를 옮김)
          └ CBase_Terrain1 : m_pModelCom->Raycast(광선, 월드행렬)
                               └ 메시마다 박스 검사 → 통과한 메시만 CMesh::Raycast(삼각형 검사)
```

---

## 1단계. Engine — CMesh가 피킹용 정점/인덱스를 남긴다

**목표**: 정적 메시가 위치와 인덱스를 CPU 쪽에도 들고 있게 한다.

### 수정 파일

| 파일 | 내용 |
|---|---|
| `Engine/Public/Mesh.h` | 멤버 2개, `Raycast` 선언 |
| `Engine/Private/Mesh.cpp` | `Initialize_Prototype_NonAnimMesh`에서 복사, `Raycast` 구현 |

### 1-1. Mesh.h

```cpp
public:
	HRESULT	Initialize_Prototype_NonAnimMesh(FILE* pFile, fmatrix_t PreTransformMatrix);
	// ...

	// 로컬 공간 광선과 삼각형 검사. vLocalDir은 정규화된 방향
	bool_t	Raycast(fvector_t vLocalOrigin, fvector_t vLocalDir, f32_t& fOutDist) const;

private:
	// 피킹용 CPU 데이터 (정적 메시만 채운다, PreTransform 적용 후 위치)
	vector<float3_t>	m_Positions;
	vector<uint32_t>	m_Indices;
```

### 1-2. Initialize_Prototype_NonAnimMesh — 복사 두 군데

정점: `PreTransformMatrix`를 곱하는 `for` 문 **다음**, `CreateBuffer` 앞에 넣는다.

```cpp
    m_Positions.resize(m_iNumVertices);
    for (uint32_t i = 0; i < m_iNumVertices; ++i)
        m_Positions[i] = pVertices[i].vPosition;
```

인덱스: `fread(&pIndices[0], ...)` 검사가 끝난 **다음**에 넣는다.

```cpp
    m_Indices.assign(pIndices.get(), pIndices.get() + m_iNumIndices);
```

- **PreTransform을 곱한 뒤의 위치**를 저장해야 화면에 그려지는 모양과 피킹 모양이 같다.
- 메모리: 정점 하나에 12바이트 + 인덱스 하나에 4바이트. 베이스 지형 기준 약 2.4MB다.
- `CModel`의 복사 생성자는 `m_Meshes`의 `shared_ptr`만 복사하므로(메시를 Clone하지 않음) 객체를 여러 개 만들어도 이 데이터는 **원형에 한 벌만** 있다.

### 1-3. CMesh::Raycast

```cpp
bool_t CMesh::Raycast(fvector_t vLocalOrigin, fvector_t vLocalDir, f32_t& fOutDist) const
{
	// 1) 메시 박스부터 검사 (빗나가면 삼각형은 볼 필요 없음)
	f32_t fBoxDist = {};
	if (false == m_tLocalBox.Intersects(vLocalOrigin, vLocalDir, fBoxDist))
		return false;

	// 2) 삼각형 검사 : 가장 가까운 것
	f32_t  fMinDist = D3D11_FLOAT32_MAX;
	bool_t bHit = false;
	for (size_t i = 0; i + 2 < m_Indices.size(); i += 3)
	{
		vector_t p0 = XMLoadFloat3(&m_Positions[m_Indices[i]]);
		vector_t p1 = XMLoadFloat3(&m_Positions[m_Indices[i + 1]]);
		vector_t p2 = XMLoadFloat3(&m_Positions[m_Indices[i + 2]]);

		f32_t fDist = {};
		if (TriangleTests::Intersects(vLocalOrigin, vLocalDir, p0, p1, p2, fDist) && fDist < fMinDist)
		{
			fMinDist = fDist;
			bHit = true;
		}
	}

	if (bHit)
		fOutDist = fMinDist;
	return bHit;
}
```

- `m_tLocalBox`는 이미 `CVIBuffer`에 있다 (`BoundingBox::CreateFromPoints`로 만들어 둠).
- **박스 검사가 핵심이다.** 메시 101개 중 광선이 지나가는 몇 개만 삼각형 검사를 하게 된다. 브러시처럼 매 프레임 쏘는 기능에서 차이가 크다.
- `TriangleTests::Intersects`와 `BoundingBox::Intersects`는 **방향이 정규화돼 있어야** 한다 (디버그에서 assert). 2단계에서 정규화해서 넘긴다.

### 확인

- Engine 빌드 성공. 실행해서 기존 화면이 그대로 나오면 된다 (그리는 코드는 건드리지 않았다).

---

## 2단계. Engine — CModel::Raycast

**목표**: 월드 공간 광선을 받아 모델 전체(메시 전부)와 검사하고 **월드 좌표 충돌 지점**을 돌려준다.

### 수정 파일

| 파일 | 내용 |
|---|---|
| `Engine/Public/Model.h` | 선언 |
| `Engine/Private/Model.cpp` | 구현 |

### 2-1. Model.h

```cpp
public:
	// 월드 광선 → 가장 가까운 충돌 지점(월드). 정적 모델만
	bool_t	Raycast(fvector_t vRayOrigin, fvector_t vRayDir, fmatrix_t matWorld,
	                float3_t& vOutHitPos, f32_t& fOutDist) const;
```

### 2-2. Model.cpp

```cpp
bool_t CModel::Raycast(fvector_t vRayOrigin, fvector_t vRayDir, fmatrix_t matWorld,
                       float3_t& vOutHitPos, f32_t& fOutDist) const
{
	if (MODEL::NONANIM != m_eType)
		return false;                                   // 애니메이션 모델은 정점이 움직여서 이 방식으로 못 한다

	// 1) 광선을 모델 로컬 공간으로 옮긴다
	const matrix_t matInvWorld  = XMMatrixInverse(nullptr, matWorld);
	const vector_t vLocalOrigin = XMVector3TransformCoord(vRayOrigin, matInvWorld);
	const vector_t vLocalDir    = XMVector3Normalize(XMVector3TransformNormal(vRayDir, matInvWorld));

	// 2) 메시마다 검사해서 가장 가까운 것
	f32_t  fMinLocalDist = D3D11_FLOAT32_MAX;
	bool_t bHit = false;
	for (const auto& pMesh : m_Meshes)
	{
		f32_t fDist = {};
		if (pMesh->Raycast(vLocalOrigin, vLocalDir, fDist) && fDist < fMinLocalDist)
		{
			fMinLocalDist = fDist;
			bHit = true;
		}
	}
	if (false == bHit)
		return false;

	// 3) 로컬 충돌 지점 → 월드. 거리도 월드 기준으로 다시 잰다 (스케일이 있으면 로컬 거리와 다르다)
	const vector_t vWorldHit = XMVector3TransformCoord(vLocalOrigin + vLocalDir * fMinLocalDist, matWorld);
	XMStoreFloat3(&vOutHitPos, vWorldHit);
	fOutDist = XMVectorGetX(XMVector3Length(vWorldHit - vRayOrigin));
	return true;
}
```

- **왜 로컬 공간으로 옮기나**: 정점 9.6만 개를 월드로 바꾸는 것보다 광선 하나를 로컬로 바꾸는 게 훨씬 싸다.
- **왜 거리를 다시 재나**: 로컬 방향을 정규화했기 때문에 로컬 거리와 월드 거리가 다르다. 여러 지형/객체 중 가장 가까운 것을 고를 때는 월드 거리로 비교해야 한다.
- `Model.cpp`에 `#include "Mesh.h"`가 이미 있는지 확인한다 (`m_Meshes[i]->Render()`를 쓰고 있으니 있을 것이다).

### 확인

- Engine 빌드 성공 → `EngineSDK/Inc/Model.h`, `Mesh.h`가 갱신됐는지 본다.

---

## 3단계. Engine — CGameObject::Raycast (공통 인터페이스)

**목표**: 맵툴이 지형의 실제 클래스를 몰라도 `pTerrain->Raycast(...)`만 부르면 되게 한다.

### 수정 파일

| 파일 | 내용 |
|---|---|
| `Engine/Public/GameObject.h` | 가상 함수 하나 (기본은 "안 맞음") |

```cpp
public:
	// 광선 피킹. 지형처럼 피킹되는 객체만 재정의한다
	virtual bool_t	Raycast(fvector_t vRayOrigin, fvector_t vRayDir, float3_t& vOutHitPos, f32_t& fOutDist)
	{
		return false;
	}
```

- 기본 구현이 `false`라서 다른 객체들은 손댈 필요가 없다.
- 나중에 `CStaticProp`도 이걸 재정의하면(박스 대신 모델 `Raycast`) **객체 선택도 정밀하게** 바꿀 수 있다. 지금은 하지 않는다.

---

## 4단계. Client — CHill, CBase_Terrain1이 Raycast 구현

### 수정 파일

| 파일 | 내용 |
|---|---|
| `Client/Public/Hill.h`, `Client/Private/Hill.cpp` | 지금 `Panel_Scene`에 있는 삼각형 반복문을 옮긴다 |
| `Client/Public/Base_Terrain1.h`, `Client/Private/Base_Terrain1.cpp` | 모델에 맡긴다 |

### 4-1. CHill

```cpp
// Hill.h
	virtual bool_t	Raycast(fvector_t vRayOrigin, fvector_t vRayDir, float3_t& vOutHitPos, f32_t& fOutDist) override;
```

```cpp
// Hill.cpp
bool_t CHill::Raycast(fvector_t vRayOrigin, fvector_t vRayDir, float3_t& vOutHitPos, f32_t& fOutDist)
{
	const auto& Vertices = m_pBufferCom->Get_Vertices();
	const auto& Indices  = m_pBufferCom->Get_Indices();

	f32_t  fMinDist = D3D11_FLOAT32_MAX;
	bool_t bHit = false;
	for (size_t i = 0; i + 2 < Indices.size(); i += 3)
	{
		vector_t p0 = XMLoadFloat3(&Vertices[Indices[i]]);
		vector_t p1 = XMLoadFloat3(&Vertices[Indices[i + 1]]);
		vector_t p2 = XMLoadFloat3(&Vertices[Indices[i + 2]]);

		f32_t fDist = {};
		if (TriangleTests::Intersects(vRayOrigin, vRayDir, p0, p1, p2, fDist) && fDist < fMinDist)
		{
			fMinDist = fDist;
			bHit = true;
		}
	}
	if (false == bHit)
		return false;

	XMStoreFloat3(&vOutHitPos, vRayOrigin + vRayDir * fMinDist);
	fOutDist = fMinDist;
	return true;
}
```

- **지금 `Panel_Scene`과 똑같은 계산**이다. 위치만 옮겼다. 지금 코드처럼 높이맵 정점을 월드로 그대로 쓰므로 Hill의 Transform이 항등일 때만 맞다 (지금과 같은 가정).

### 4-2. CBase_Terrain1

```cpp
// Base_Terrain1.h
public:
	virtual bool_t	Raycast(fvector_t vRayOrigin, fvector_t vRayDir, float3_t& vOutHitPos, f32_t& fOutDist) override;
```

```cpp
// Base_Terrain1.cpp
bool_t CBase_Terrain1::Raycast(fvector_t vRayOrigin, fvector_t vRayDir, float3_t& vOutHitPos, f32_t& fOutDist)
{
	return m_pModelCom->Raycast(vRayOrigin, vRayDir, m_pTransformCom->Get_World(), vOutHitPos, fOutDist);
}
```

- 월드 행렬을 넘기므로 나중에 지형을 옮기거나 돌려도 피킹은 맞는다.

### 확인

- Client 빌드 성공. (`Hill.cpp`, `Base_Terrain1.cpp`는 맵툴 프로젝트에도 들어 있으니 맵툴도 같이 빌드된다.)

---

## 5단계. 맵툴 — Panel_Scene 피킹을 Raycast 하나로

**목표**: `PickTerrain`과 `Brush`에 복사돼 있는 반복문을 지우고, 지형 종류와 상관없는 함수 하나를 쓴다.

### 수정 파일

| 파일 | 내용 |
|---|---|
| `MapTool/Public/Panel_Scene.h` | `Pick_TerrainPos` 선언 |
| `MapTool/Private/Panel_Scene.cpp` | 구현, `PickTerrain`/`Brush` 교체 |

### 5-1. Pick_TerrainPos

```cpp
// Panel_Scene.h (private)
	bool_t	Pick_TerrainPos(vector_t vRayOrigin, vector_t vRayDir, float3_t& vOutPos);
```

```cpp
// Panel_Scene.cpp
bool_t CPanel_Scene::Pick_TerrainPos(vector_t vRayOrigin, vector_t vRayDir, float3_t& vOutPos)
{
	auto pTerrain = CGameInstance::Get().Find_GameObject(ETOUI(LEVEL::MAPTOOL), L"Layer_Terrain", L"Terrain");
	if (nullptr == pTerrain || pTerrain->Is_Dead())
		return false;

	f32_t fDist = {};
	return pTerrain->Raycast(vRayOrigin, vRayDir, vOutPos, fDist);
}
```

### 5-2. PickTerrain 교체

`if (vDrag.x * vDrag.x ...)` 안쪽을 이렇게 바꾼다.

```cpp
        if (vDrag.x * vDrag.x + vDrag.y * vDrag.y < 25.f)    // 5픽셀 미만 이동 = 클릭으로 판단
        {
            if (Pick_TerrainPos(vRayOrigin, vRayDir, m_vPickPos))
                ImGui::OpenPopup("SceneMenu");
        }
```

- `Find_GameObject`/`dynamic_pointer_cast<CHill>` 부분은 `Pick_TerrainPos` 안으로 들어갔으니 위쪽에서 지운다.
- **지금 코드의 버그도 같이 고쳐진다**: 지금은 안 맞아도 팝업이 열려서, 메뉴를 누르면 **이전에 찍었던 위치**에 객체가 생긴다. 맞았을 때만 팝업을 연다.

### 5-3. Brush 교체

`auto pTerrain = ...`부터 `if (bHit) { ... }`까지를 이렇게 바꾼다.

```cpp
        if (Pick_TerrainPos(vRayOrigin, vRayDir, m_vPickPos))
            Create_Object(s_Placeables[0].pPrototypeTag, m_vPickPos, m_Context.strBrushModelTag);
```

### 확인

- 지금 쓰던 `CHill` 지형으로 먼저 테스트한다. **우클릭 배치, 브러시 배치가 전과 똑같이** 되면 리팩터링이 맞게 된 것이다. 여기까지는 베이스 지형 없이도 확인할 수 있다.
- `MapTool` 안에서 `CHill`을 검색해서, 지형을 `CHill`로 가정하는 곳이 더 있는지 본다 (`Panel_Scene.cpp`의 `PickObject` / 지우개 / 기즈모 쪽 `dynamic_pointer_cast<CHill>`은 `Layer_Map` 객체를 거르는 용도라 그대로 둬도 된다).

---

## 6단계. 맵툴 — 베이스 지형 원형 등록

### 수정 파일

| 파일 | 내용 |
|---|---|
| `MapTool/Private/Loader_MapTool.cpp` | 모델 원형 + 객체 원형 |

### 6-1. 모델 원형 ("모델을 준비중입니다." 부분)

```cpp
    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::MAPTOOL), Proto::Model_BaseTerrain1,
        CModel::Create(m_pDevice, m_pContext, MODEL::NONANIM,
            "../../../Resource/Levels/05_Base_SceneV2/05_Base_SceneV2.bin"))))
        return E_FAIL;
```

### 6-2. 객체 원형 ("객체원형 준비중입니다." 부분)

```cpp
#include "Base_Terrain1.h"   // 파일 맨 위

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::MAPTOOL), Proto::Obj_BaseTerrain1,
        CBase_Terrain1::Create(m_pDevice, m_pContext))))
        return E_FAIL;
```

- `CBase_Terrain1::Ready_Components`는 `m_iLevelIndex`로 모델을 찾는다. 이 값은 `CPrototype_Manager::Add_Prototype`/`Clone`이 **원형을 등록한 레벨로 자동으로 넣어 준다.** MAPTOOL에 등록했으니 MAPTOOL에서 모델을 찾는다. Desc를 따로 넘길 필요가 없다.
- 셰이더(`VS_MODEL`, `PS_MODEL`)는 `CBase_Terrain1`이 `LEVEL::STATIC`에서 찾는데, 맵툴 `ToolMainApp`이 이미 STATIC에 등록해 둔다.
- 모델 태그 `Proto::Model_BaseTerrain1` = `levels/05_base_scenev2/05_base_scenev2.bin`. 장식 폴더(`MapProps/Base`)에는 이 파일이 없어서 **콤보에 지형이 섞이지 않는다.**
- 7MB 모델이라 로딩이 조금 늘어난다.

---

## 7단계. 맵툴 — Hierarchy에서 베이스 지형 만들기

### 수정 파일

| 파일 | 내용 |
|---|---|
| `MapTool/Public/EditorUI_Defines.h` | `s_Placeables`에 항목 추가 |
| `MapTool/Public/Panel_Hierarchy.h`, `MapTool/Private/Panel_Hierarchy.cpp` | `Create_BaseTerrain` |

### 7-1. s_Placeables — **맨 뒤에** 추가

```cpp
static constexpr PLACEABLE s_Placeables[] = {
	{ "Add Static_Prop",   Proto::Obj_StaticProp },
	{ "Add Terrain",       Proto::Obj_Hill },
	{ "Add Base Terrain",  Proto::Obj_BaseTerrain1 },
};
```

- `Panel_Scene`이 `s_Placeables[0]`(StaticProp)을 쓰고 있으니 **순서를 바꾸지 않는다.**

### 7-2. Create_Object 분기 + Create_BaseTerrain

```cpp
void CPanel_Hierarchy::Create_Object(const wstring_t& pPrototypeTag)
{
    if (pPrototypeTag == Proto::Obj_Hill)
        Create_Terrain();
    else if (pPrototypeTag == Proto::Obj_BaseTerrain1)
        Create_BaseTerrain();
    else
        Create_StaticProp(pPrototypeTag);
}

void CPanel_Hierarchy::Create_BaseTerrain()
{
    const wstring_t strTag = L"Terrain";                // 피킹이 이 태그로 지형을 찾는다

    if (nullptr != CGameInstance::Get().Find_GameObject(ETOUI(LEVEL::MAPTOOL), TEXT("Layer_Terrain"), strTag))
    {
        MSG_BOX("Terrain already exists");
        return;
    }

    if (FAILED(CGameInstance::Get().Add_GameObject(ETOUI(LEVEL::MAPTOOL), Proto::Obj_BaseTerrain1,
        ETOUI(LEVEL::MAPTOOL), TEXT("Layer_Terrain"), strTag)))
    {
        MSG_BOX("Create Failed : Base Terrain");
        return;
    }
}
```

- 태그를 `"Terrain"` 하나로 쓰는 이유: 피킹은 지형이 **하나**라고 가정하고 이 이름으로 찾는다. 그래서 Hill과 베이스 지형은 동시에 만들 수 없다 (이미 있으면 막힌다).
- `Create_Terrain`처럼 만든 뒤 `m_Context.Select`를 부르지 않았다. 베이스 지형은 `CMapObject`가 아니라서, Inspector가 `CMapObject`로 가정하는 곳이 있으면 문제가 될 수 있다. 선택이 필요하면 Inspector가 `dynamic_pointer_cast`로 거르는지 먼저 확인한다.
- `Panel_Hierarchy.h`에 `void Create_BaseTerrain();` 선언을 추가한다.

### 확인

1. Hierarchy 빈 곳 우클릭 → **Add Base Terrain** → 베이스 지형이 보인다.
2. Scene 창에서 지형 위를 우클릭 → 메뉴가 뜬다 → Add Static_Prop → **클릭한 지점**에 장식이 생긴다.
3. 지형 바깥(하늘)을 우클릭 → 메뉴가 안 뜬다.
4. 브러시(PAINT) 모드로 드래그 → 지형 표면을 따라 장식이 깔린다. 프레임이 크게 떨어지지 않는지 본다.

---

## 8. 최종 확인과 주의

### 클라이언트에서 같은 자리에 나오는지

1. 맵툴에서 장식 몇 개 배치 → **Save As** → `Resource/SceneData/Base.map`
2. 클라이언트 실행 → 베이스 레벨 → 같은 위치에 장식이 있다.

### 주의

- **지형 Transform을 맵툴과 클라이언트에서 같게 둔다.** 둘 다 지금은 항등 행렬이다. 한쪽만 회전/스케일을 주면 저장한 장식이 전부 어긋난다. 바꿀 거라면 양쪽을 같은 값으로 바꾼다.
- 클라이언트 `Loading_For_BaseLV`의 `PreTransformMatrix = XMMatrixRotationY(90.f)`는 **쓰이지 않는 값**이다 (`CModel::Create`에 안 넘김). 넘기게 되면 `XMMatrixRotationY`는 **라디안**이라 `XMConvertToRadians(90.f)`로 써야 하고, 맵툴 6-1에도 같은 행렬을 넘겨야 한다.
- **성능**: 우클릭 한 번은 문제없다. 브러시는 매 프레임 쏘므로, 느리면 `CMesh::Raycast`의 박스 검사가 제대로 거르는지(빗나간 메시에서 바로 `false`가 나오는지) 먼저 확인한다.
- **메모리**: 1단계 때문에 모든 정적 모델이 CPU 정점을 들고 있게 된다. 장식이 아주 많아져서 부담되면 `CModel::Create`에 "피킹 데이터 보관" 플래그를 추가해서 지형만 켠다.
- **애니메이션 모델은 안 된다**: `CModel::Raycast`가 `NONANIM`이 아니면 `false`를 돌려준다.

### 작업 순서 요약

| 순서 | 단계 | 끝나면 되는 것 |
|---|---|---|
| 1 | 1~3단계 Engine | 모델 피킹 함수 준비 (Engine 빌드, 화면은 그대로) |
| 2 | 4단계 Client | Hill, 베이스 지형이 `Raycast`를 가진다 |
| 3 | 5단계 Panel_Scene | **Hill로 테스트**: 우클릭/브러시가 전과 똑같다 |
| 4 | 6~7단계 맵툴 | 베이스 지형 생성 → 지형 위에 배치 |
| 5 | 8 | `Base.map` 저장 → 클라이언트에서 같은 자리 |
