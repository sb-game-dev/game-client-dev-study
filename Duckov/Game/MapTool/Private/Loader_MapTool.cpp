#include "Loader_MapTool.h"
#include "SkyBox.h"
#include "MapTool_Cam.h"
#include "StaticProp.h"
#include "Hill.h"
#include "Fog.h"
#include "MapFile.h"
#include "Base_Terrain1.h"
#include "Lab_Terrain1.h"
#include <filesystem>
namespace fs = std::filesystem;

namespace
{
    struct MODEL_FOLDER
    {
        const wchar_t* pPath;
        bool_t         bRecursive;   // 하위 폴더까지 볼지
    };

    // 맵툴에서 배치할 모델 폴더. 작업할 레벨만 주석을 풀어서 넣는다.
    // - 모두 원작 씬에서 "켜져 있던" 장식만 모은 폴더 (_MaskTint를 디퓨즈에 구워 둠)
    // - 폴더 하나에 수백 개라 다 켜면 맵툴 로딩이 길어지고 콤보 목록도 길어진다
    // - MapProps 밖의 폴더를 넣으면 Panel_Inspector의 "mapprops/" 필터도 같이 고친다
    constexpr MODEL_FOLDER s_ModelFolders[] = {
        // 베이스1 (05_Base_SceneV2)       
        { L"../../../Resource/MapProps/Base/Main",   false },

        // 베이스2 (06_Base_SceneV2_Sub_01)
        // { L"../../../Resource/MapProps/Base/Sub_01", false },

        // 제로존 (14_Level_GroundZero_1)  
        { L"../../../Resource/MapProps/ZeroZone",    false },

        // 연구실1 (31_Level_JLab_1)
        //{ L"../../../Resource/MapProps/Lab/Lab1",    false },

        // 연구실2 (32_Level_JLab_2)
        // { L"../../../Resource/MapProps/Lab/Lab2",    false },
    };

    void Collect_ModelFile(const fs::directory_entry& Entry, vector<wstring_t>& FilePaths)
    {
        // Entry-> 폴더를 돌며 만나는 항목 하나
        // 일반 파일이 아닌 것은 읽지 않는다
        if (false == Entry.is_regular_file())
            return;

        // 확장자를 꺼낸다.
        wstring_t strExt = Entry.path().extension().wstring();

        // 확장자을 소문자로 바꾼다.
        for (size_t i = 0; i < strExt.size(); ++i)
            strExt[i] = static_cast<wchar_t>(towlower(strExt[i]));

        // 확장자가 .bin이면 파일 목록에 추가한다.
        if (L".bin" == strExt)
            FilePaths.push_back(Entry.path().generic_wstring());
    }
}

CLoader_MapTool::CLoader_MapTool(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
    : m_pDevice{ pDevice }
    , m_pContext{ pContext }
{
}

CLoader_MapTool::~CLoader_MapTool()
{
    Free();
}

// 서브 스레드
uint32_t APIENTRY ThreadMain_MapTool(void* pArg)
{
    auto       pLoader = static_cast<CLoader_MapTool*>(pArg);

    if (FAILED(pLoader->Loading()))
        return 1;

    return 0;
}

HRESULT CLoader_MapTool::Initialize(LEVEL eNextLevel)
{
    InitializeCriticalSection(&m_CriticalSection);

    m_eNextLevelID = eNextLevel;

    m_hThread = (HANDLE)_beginthreadex(nullptr, 0, ThreadMain_MapTool, this, 0, nullptr);
    if (0 == m_hThread)
        return E_FAIL;

    return S_OK;
}

HRESULT CLoader_MapTool::Loading()
{
    EnterCriticalSection(&m_CriticalSection);

    CoInitializeEx(nullptr, 0);       // WIC 텍스처(png) 로드에 필요

    HRESULT hr = {};
    switch (m_eNextLevelID)
    {
    case Client::LEVEL::MAPTOOL:
        hr = Loading_For_MapToolLV();
        break;
    }
    if (FAILED(hr))
        return E_FAIL;

    CoUninitialize();
    LeaveCriticalSection(&m_CriticalSection);

    return S_OK;
}

// 메인 스레드
HRESULT CLoader_MapTool::Draw_Debug()
{
    SetWindowText(g_hWnd, m_szLoadingText);
    return S_OK;
}

HRESULT CLoader_MapTool::Loading_For_MapToolLV()
{
    lstrcpy(m_szLoadingText, TEXT("텍스쳐를 준비중입니다."));

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::MAPTOOL), Proto::Texture_SkyBox,
        CTexture::Create(m_pDevice, m_pContext, TEXT("../../../Resource/Ex/proc_preview_Cube.dds"), 1))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::MAPTOOL), Normalize_AssetPath(TEXT("../../../Resource/Duckov_Extract/Terrain/Terrain_GroundZero_Crop/splat_0.png")),
        CTexture::Create(m_pDevice, m_pContext, TEXT("../../../Resource/Duckov_Extract/Terrain/Terrain_GroundZero_Crop/splat_0.png"), 1))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::MAPTOOL), Normalize_AssetPath(TEXT("../../../Resource/Duckov_Extract/Terrain/Terrain_GroundZero_Crop/Layer%d.png")),
        CTexture::Create(m_pDevice, m_pContext, TEXT("../../../Resource/Duckov_Extract/Terrain/Terrain_GroundZero_Crop/Layer%d.png"), 3))))
        return E_FAIL;

    lstrcpy(m_szLoadingText, TEXT("모델을 준비중입니다."));

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::MAPTOOL), Normalize_AssetPath(TEXT("../../../Resource/Duckov_Extract/Terrain/Terrain_GroundZero_Crop/height_321x321_16bit.raw")),
        CVIBuffer_Terrain::Create(m_pDevice, m_pContext, L"../../../Resource/Duckov_Extract/Terrain/Terrain_GroundZero_Crop/height_321x321_16bit.raw"))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::MAPTOOL), Proto::Model_BaseTerrain1,
        CModel::Create(m_pDevice, m_pContext, MODEL::NONANIM,
            "../../../Resource/Levels/05_Base_SceneV2/05_Base_SceneV2_Map.bin"))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::MAPTOOL), Proto::Model_LabTerrain1,
        CModel::Create(m_pDevice, m_pContext, MODEL::NONANIM,
            "../../../Resource/Levels/31_Level_jLab_1/31_Level_jLab_1_Map.bin"))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::MAPTOOL), Proto::Model_LabTerrain2,
        CModel::Create(m_pDevice, m_pContext, MODEL::NONANIM,
            "../../../Resource/Levels/32_Level_jLab_2/32_Level_jLab_2_Map.bin"))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::MAPTOOL), Proto::VIBuffer_Cube,
        CVIBuffer_Cube::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    for (const auto& Folder : s_ModelFolders)
        if (FAILED(Add_ModelsInFolder(Folder.pPath, Folder.bRecursive)))
            return E_FAIL;

    lstrcpy(m_szLoadingText, TEXT("셰이더를 준비중입니다."));

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::MAPTOOL), Proto::VS_VTXTEX,
        CVertexShader::Create(m_pDevice, m_pContext, L"../Bin/Shader/Model_VertexShader.hlsl", VTXNORM::Elements, VTXNORM::iNumElements, "VS_MAIN"))))
        return E_FAIL;
    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::MAPTOOL), Proto::PS_VTXTEX_NOLIGHT,
        CPixelShader::Create(m_pDevice, m_pContext, L"../Bin/Shader/Model_PixelShader.hlsl", "PS_MAIN_NOLIGHT"))))
        return E_FAIL;
    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::MAPTOOL), Proto::PS_CUBE_SKY,
        CPixelShader::Create(m_pDevice, m_pContext, L"../Bin/Shader/Cube_PixelShader.hlsl", "PS_MAIN_SKY"))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::MAPTOOL), Proto::VS_TERRAIN,
        CVertexShader::Create(m_pDevice, m_pContext, L"../Bin/Shader/Model_VertexShader.hlsl", VTXNORM::Elements, VTXNORM::iNumElements, "VS_TERRAIN"))))
        return E_FAIL;
    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::MAPTOOL), Proto::PS_TERRAIN,
        CPixelShader::Create(m_pDevice, m_pContext, L"../Bin/Shader/Model_PixelShader.hlsl", "PS_TERRAIN"))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::MAPTOOL), Proto::VS_MODEL,
        CVertexShader::Create(m_pDevice, m_pContext, L"../Bin/Shader/Model_VertexShader.hlsl", VTXMESH::Elements, VTXMESH::iNumElements, "VS_MAIN_MODEL"))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::MAPTOOL), Proto::VS_CUBE_SKY,
        CVertexShader::Create(m_pDevice, m_pContext, L"../Bin/Shader/Cube_VertexShader.hlsl", VTXCUBE::Elements, VTXCUBE::iNumElements, "VS_MAIN_SKY"))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::MAPTOOL), Proto::PS_MODEL,
        CPixelShader::Create(m_pDevice, m_pContext, L"../Bin/Shader/Model_PixelShader.hlsl", "PS_MAIN_MODEL"))))
        return E_FAIL;

    lstrcpy(m_szLoadingText, TEXT("객체원형 준비중입니다."));

    // Navigation
    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::MAPTOOL), Proto::Lab1_Navigation,
        CNavigation::Create(m_pDevice, m_pContext, L"../../../Resource/SceneData/Lab1_NavMesh.data"))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::MAPTOOL), Proto::ZeroZone_Navigation,
        CNavigation::Create(m_pDevice, m_pContext, L"../../../Resource/SceneData/ZeroZone_NavMesh.data"))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::MAPTOOL), Proto::Base1_Navigation,
        CNavigation::Create(m_pDevice, m_pContext, L"../../../Resource/SceneData/Base_NavMesh.data"))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::MAPTOOL), Proto::Obj_BaseTerrain1,
        CBase_Terrain1::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::MAPTOOL), Proto::Obj_LabTerrain1,
        CLab_Terrain1::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::MAPTOOL), Proto::Obj_SkyBox,
        CSkyBox::Create(m_pDevice, m_pContext))))
        return E_FAIL;
    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::MAPTOOL), Proto::Obj_MapToolCam,
        CMapTool_Cam::Create(m_pDevice, m_pContext))))
        return E_FAIL;
    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::MAPTOOL), Proto::Obj_StaticProp,
        CStaticProp::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::MAPTOOL), Proto::Obj_Hill,
        CHill::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::MAPTOOL), Proto::Obj_Fog,
        CFog::Create(m_pDevice, m_pContext))))
        return E_FAIL;
    lstrcpy(m_szLoadingText, TEXT("로딩이 완료되었습니다."));

    m_isFinished = true;
    return S_OK;
}

HRESULT CLoader_MapTool::Add_ModelsInFolder(const wstring_t& strFolder, bool_t bRecursive)
{
    error_code ec;
    if (false == fs::is_directory(strFolder, ec))
        return S_OK;

    vector<wstring_t> FilePaths;

    if (bRecursive)
    {
        // 하위 폴더까지 전부 내려가며 순회
        for (const auto& Entry : fs::recursive_directory_iterator(strFolder, ec))
            Collect_ModelFile(Entry, FilePaths);
    }
    else
    {
        // 해당 폴더 바로 아래 항목만 확인
        for (const auto& Entry : fs::directory_iterator(strFolder, ec))
            Collect_ModelFile(Entry, FilePaths);
    }
    return CMapFile::Register_ModelPrototypes(m_pDevice, m_pContext, ETOUI(LEVEL::MAPTOOL), FilePaths);
}

shared_ptr<CLoader_MapTool> CLoader_MapTool::Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext, LEVEL eNextLevelID)
{
    auto pInstance = shared_ptr<CLoader_MapTool>(new CLoader_MapTool(pDevice, pContext));

    if (FAILED(pInstance->Initialize(eNextLevelID)))
        pInstance.reset();
    return pInstance;
}

void CLoader_MapTool::Free()
{
    WaitForSingleObject(m_hThread, INFINITE);
    CloseHandle(m_hThread);
    DeleteCriticalSection(&m_CriticalSection);
}