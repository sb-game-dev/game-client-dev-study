#include "Loader.h"
#include "BackGround.h"
#include "Cube.h"
#include "Hill.h"
#include "QuarterView_Cam.h"
#include "Fog.h"
#include "Mirror.h"
#include "SkyBox.h"
#include "Cube_Instance.h"
#include "Tree_Instance.h"
#include "StaticProp.h"
#include "TargetDummy.h"
#include "Body_TargetDummy.h"
#include "Helmet_TargetDummy.h"
#include "Armor_TargetDummy.h"
#include "Weapon_TargetDummy.h"
#include "Base_Terrain1.h"
#include "MapFile.h"
#include "LevelTrigger.h"
#include "SandBag.h"
#include "Wolf.h"
#include "Little_Duck.h"
#include "DeadBox.h"
#include "DeadBox_Manager.h"
#include "InteractBigCircle.h"
#include "InteractSmallCircle.h"
#include "SelectOption.h"
#include "LootBox.h"
#include "Door_Swing.h"
#include "Lab_Terrain1.h"
#include "Roof_Cutaway.h"

CLoader::CLoader(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
    : m_pDevice{pDevice}
    , m_pContext{ pContext }
{
}

CLoader::~CLoader()
{
    Free();
}

// 서브 스레드
uint32_t APIENTRY ThreadMain(void* pArg)
{
    auto       pLoader = static_cast<CLoader*>(pArg);

    // 서브 스레드
    if (FAILED(pLoader->Loading()))
        return 1;

    return 0;
}

HRESULT CLoader::Initialize(LEVEL eNextLevel)
{
    InitializeCriticalSection(&m_CriticalSection);

    m_eNextLevelID = eNextLevel;

    m_hThread = (HANDLE)_beginthreadex(nullptr, 0, ThreadMain, this, 0, nullptr);
    if (0 == m_hThread)
        return E_FAIL;

    return S_OK;
}


HRESULT CLoader::Loading()
{
    //메모리를 공유하는 임계영역에 접근
    EnterCriticalSection(&m_CriticalSection);

    // 현재 스레드에서 COM 라이브러리를 사용할 수 있도록 초기화
    CoInitializeEx(nullptr, 0);

    HRESULT hr = {};
    switch (m_eNextLevelID)
    {
    case Client::LEVEL::MAIN_MENU:  hr = Loading_For_LogoLV();      break;
    case Client::LEVEL::BASE:       hr = Loading_For_BaseLV();      break;
    case Client::LEVEL::ZEROZONE:   hr = Loading_For_ZeroZoneLV();  break;
    case Client::LEVEL::LAB_1:      hr = Loading_For_Lab1LV();      break;
    }
    if (SUCCEEDED(hr))
        hr = Loading_MapModelPrototypes();
    // 맵 장식 모델까지 등록한 뒤에 로딩 완료 (메인 스레드가 레벨을 만들기 전에)
    if (SUCCEEDED(hr))
        m_isFinished = true;
    else
        m_isFinished = true;
    // 현재 스레드에서 COM 라이브러리를 사용할 수 있도록 초기화 해체
    CoUninitialize();
    //메모리를 공유하는 임계영역을 떠남
    LeaveCriticalSection(&m_CriticalSection);

    return S_OK;
}

// 메인 스레드
HRESULT CLoader::Draw_Debug()
{
    SetWindowText(g_hWnd, m_szLoadingText);
    return S_OK;
}



// 서브 스레드
HRESULT CLoader::Loading_For_LogoLV()
{
    lstrcpy(m_szLoadingText, TEXT("텍스쳐를 준비중입니다."));
    for (uint32_t i = 0; i < 99999999; i++)
        uint32_t iData = 10;

    lstrcpy(m_szLoadingText, TEXT("모델을 준비중입니다."));
    for (uint32_t i = 0; i < 99999999; i++)
        uint32_t iData = 10;

    lstrcpy(m_szLoadingText, TEXT("셰이더를 준비중입니다."));
    for (uint32_t i = 0; i < 99999999; i++)
        uint32_t iData = 10;

    lstrcpy(m_szLoadingText, TEXT("객체원형 준비중입니다."));

    lstrcpy(m_szLoadingText, TEXT("로딩이 완료되었습니다."));

    return S_OK;
}

HRESULT CLoader::Loading_For_BaseLV()
{
    lstrcpy(m_szLoadingText, TEXT("텍스쳐를 준비중입니다."));

    lstrcpy(m_szLoadingText, TEXT("모델을 준비중입니다."));

    matrix_t PreTransformMatrix = XMMatrixRotationY(90.f);

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID),
        Proto::Model_BaseTerrain1,
        CModel::Create(m_pDevice, m_pContext, MODEL::NONANIM,
            "../../../Resource/levels/05_base_scenev2/05_base_scenev2_map.bin"))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID),
        Proto::Model_TargetDummy,
        CModel::Create(m_pDevice, m_pContext, MODEL::NONANIM,
            "../../../Resource/Characters/CharacterModel_Dummy_1/CharacterModel_Dummy_1.bin"))))
        return E_FAIL;
    PreTransformMatrix = XMMatrixScaling(0.6f, 0.6f, 0.6f);

    lstrcpy(m_szLoadingText, TEXT("네비게이션을 준비중입니다."));

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Base1_Navigation,
        CNavigation::Create(m_pDevice, m_pContext, L"../../../Resource/SceneData/Base_NavMesh.data"))))
        return E_FAIL;

    lstrcpy(m_szLoadingText, TEXT("객체원형 준비중입니다."));

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_QuaterViewCam,
        CQuarterView_Cam::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_SandBag,
        CSandBag::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_Fog,
        CFog::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_StaticProp,
        CStaticProp::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_TargetDummy,
        CTargetDummy::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_Body_TargetDummy,
        CBody_TargetDummy::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_Helmet_TargetDummy,
        CHelmet_TargetDummy::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_Armor_TargetDummy,
        CArmor_TargetDummy::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_Weapon_TargetDummy,
        CWeapon_TargetDummy::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_BaseTerrain1,
        CBase_Terrain1::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_LevelTrigger,
        CLevelTrigger::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_InteractBigCircle,
        CInteractBigCircle::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_InteractSmallCircle,
        CInteractSmallCircle::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_SelectOption,
        CSelectOption::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    lstrcpy(m_szLoadingText, TEXT("로딩이 완료되었습니다."));

    return S_OK;
}

HRESULT CLoader::Loading_For_ZeroZoneLV()
{
    lstrcpy(m_szLoadingText, TEXT("텍스쳐를 준비중입니다."));

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Texture_Cube,
        CTexture::Create(m_pDevice, m_pContext, TEXT("../../../Resource/Ex/WireFence_Cube.dds"), 1))))
        return E_FAIL;
    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Texture_Hill,
        CTexture::Create(m_pDevice, m_pContext, TEXT("../../../Resource/Ex/grass.dds"), 1))))
        return E_FAIL;
    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Texture_SkyBox,
        CTexture::Create(m_pDevice, m_pContext, TEXT("../../../Resource/Ex/SkyCube_Cube.dds"), 1))))
        return E_FAIL;
    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Texture_Mirror,
        CTexture::Create(m_pDevice, m_pContext, TEXT("../../../Resource/Ex/ice.dds"), 1))))
        return E_FAIL;


    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Normalize_AssetPath(L"../../../Resource/Duckov_Extract/Terrain/Terrain_GroundZero_Crop/splat_0.png"),
        CTexture::Create(m_pDevice, m_pContext, TEXT("../../../Resource/Duckov_Extract/Terrain/Terrain_GroundZero_Crop/splat_0.png"), 1))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Normalize_AssetPath(L"../../../Resource/Duckov_Extract/Terrain/Terrain_GroundZero_Crop/Layer%d.png"),
        CTexture::Create(m_pDevice, m_pContext, TEXT("../../../Resource/Duckov_Extract/Terrain/Terrain_GroundZero_Crop/Layer%d.png"), 3))))
        return E_FAIL;

    lstrcpy(m_szLoadingText, TEXT("모델을 준비중입니다."));

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID),
        Normalize_AssetPath(TEXT("Duckov_Extract/Terrain/Terrain_GroundZero_Crop/height_321x321_16bit.raw")),
        CVIBuffer_Terrain::Create(m_pDevice, m_pContext,
            TEXT("../../../Resource/Duckov_Extract/Terrain/Terrain_GroundZero_Crop/height_321x321_16bit.raw")))))
        return E_FAIL;

    matrix_t PreTransformMatrix = XMMatrixRotationY(180.f);

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID),
        Proto::Model_Tree_01,
        CModel::Create(m_pDevice, m_pContext, MODEL::NONANIM,
            "../../../Resource/Mesh/Tree/Pfb_Tree_01_1.bin"))))
        return E_FAIL;
    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID),
        Proto::Model_LittleDuck,
        CModel::Create(m_pDevice, m_pContext, MODEL::ANIM,
            "../../../Resource/Characters/CharacterModel_Duck_Boss_1/CharacterModel_Duck_Boss_1.bin"))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID),
        Proto::Model_BBQ,
        CModel::Create(m_pDevice, m_pContext, MODEL::NONANIM,
            "../../../Resource/prefabs/lootboxes/lootbox_enemydie_template.bin"))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID),
        Proto::Model_DeadBox,
        CModel::Create(m_pDevice, m_pContext, MODEL::NONANIM,
            "../../../Resource/prefabs/lootboxes/lootbox_enemydie_box.bin"))))
        return E_FAIL;

    lstrcpy(m_szLoadingText, TEXT("셰이더를 준비중입니다."));



    lstrcpy(m_szLoadingText, TEXT("네비게이션 준비중입니다."));
    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::ZeroZone_Navigation,
        CNavigation::Create(m_pDevice, m_pContext, L"../../../Resource/SceneData/ZeroZone_NavMesh.data"))))
        return E_FAIL;
    lstrcpy(m_szLoadingText, TEXT("객체원형 준비중입니다."));
    
    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_Hill,
        CHill::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_SandBag,
        CSandBag::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_Wolf,
        CWolf::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_QuaterViewCam,
        CQuarterView_Cam::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_SkyBox,
        CSkyBox::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_Fog,
        CFog::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_Mirror,
        CMirror::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_StaticProp,
        CStaticProp::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_LittleDuck,
        CLittle_Duck::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_Body_TargetDummy,
        CBody_TargetDummy::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_Helmet_TargetDummy,
        CHelmet_TargetDummy::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_Armor_TargetDummy,
        CArmor_TargetDummy::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_Weapon_TargetDummy,
        CWeapon_TargetDummy::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_DeadBox,
        CDeadBox::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_InteractBigCircle,
        CInteractBigCircle::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_InteractSmallCircle,
        CInteractSmallCircle::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_SelectOption,
        CSelectOption::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_DeadBox_Manager,
        CDeadBox_Manager::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_LootBox,
        CLootBox::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_LevelTrigger,
        CLevelTrigger::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_Door_Swing,
        CDoor_Swing::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_Roof_Cutaway,
        CRoof_Cutaway::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    lstrcpy(m_szLoadingText, TEXT("로딩이 완료되었습니다."));

    return S_OK;
}

HRESULT CLoader::Loading_For_Lab1LV()
{
    lstrcpy(m_szLoadingText, TEXT("텍스쳐를 준비중입니다."));


    lstrcpy(m_szLoadingText, TEXT("모델을 준비중입니다."));
    

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Model_LabTerrain1,
        CModel::Create(m_pDevice, m_pContext, MODEL::NONANIM,
            "../../../Resource/Levels/31_Level_jLab_1/31_Level_jLab_1_Map.bin"))))
        return E_FAIL;

    matrix_t PreTransformMatrix = XMMatrixRotationY(180.f);

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID),
        Proto::Model_BBQ,
        CModel::Create(m_pDevice, m_pContext, MODEL::NONANIM,
            "../../../Resource/prefabs/lootboxes/lootbox_enemydie_template.bin"))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID),
        Proto::Model_DeadBox,
        CModel::Create(m_pDevice, m_pContext, MODEL::NONANIM,
            "../../../Resource/prefabs/lootboxes/lootbox_enemydie_box.bin"))))
        return E_FAIL;

    lstrcpy(m_szLoadingText, TEXT("셰이더를 준비중입니다."));


    lstrcpy(m_szLoadingText, TEXT("네비게이션 준비중입니다."));

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Lab1_Navigation,
        CNavigation::Create(m_pDevice, m_pContext, L"../../../Resource/SceneData/Lab1_NavMesh.data"))))
        return E_FAIL;

    lstrcpy(m_szLoadingText, TEXT("객체원형 준비중입니다."));

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_LabTerrain1,
        CLab_Terrain1::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_SandBag,
        CSandBag::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_Wolf,
        CWolf::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_QuaterViewCam,
        CQuarterView_Cam::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_Fog,
        CFog::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_StaticProp,
        CStaticProp::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_LittleDuck,
        CLittle_Duck::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_Helmet_TargetDummy,
        CHelmet_TargetDummy::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_Armor_TargetDummy,
        CArmor_TargetDummy::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_Weapon_TargetDummy,
        CWeapon_TargetDummy::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_DeadBox,
        CDeadBox::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_InteractBigCircle,
        CInteractBigCircle::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_InteractSmallCircle,
        CInteractSmallCircle::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_SelectOption,
        CSelectOption::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_DeadBox_Manager,
        CDeadBox_Manager::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_LootBox,
        CLootBox::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_LevelTrigger,
        CLevelTrigger::Create(m_pDevice, m_pContext))))
        return E_FAIL;
    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_Door_Swing,
        CDoor_Swing::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(m_eNextLevelID), Proto::Obj_Roof_Cutaway,
        CRoof_Cutaway::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    lstrcpy(m_szLoadingText, TEXT("로딩이 완료되었습니다."));
    return S_OK;
}

HRESULT CLoader::Loading_MapModelPrototypes()
{
    const wchar_t* pMapPath = Get_MapFilePath(m_eNextLevelID);
    if (nullptr == pMapPath)
        return S_OK;
    lstrcpy(m_szLoadingText, TEXT("맵 장식을 준비중입니다."));

    vector<MAPFILE_ENTRY> Entries;
    if(FAILED(CMapFile::Load_Entries(pMapPath, Entries)))
        return E_FAIL;

    return CMapFile::Register_ModelPrototypes(m_pDevice,m_pContext,ETOUI(m_eNextLevelID),CMapFile::Collect_UniqueModelPaths(Entries));
}
shared_ptr<CLoader> CLoader::Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext, LEVEL eNextLevelID)
{
    auto pInstance = shared_ptr<CLoader>(new CLoader(pDevice, pContext));

    if (FAILED(pInstance->Initialize(eNextLevelID)))
        pInstance.reset();
    return pInstance;
}

void CLoader::Free()
{
    WaitForSingleObject(m_hThread, INFINITE);

    //DeleteObject(m_hThread);

    CloseHandle(m_hThread);

    DeleteCriticalSection(&m_CriticalSection);
}