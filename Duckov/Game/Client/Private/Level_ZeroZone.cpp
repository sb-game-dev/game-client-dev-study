#include "Level_ZeroZone.h"
#include "Cube.h"
#include "Player.h"
#include "Hill.h"
#include "Player_PointLight.h"
#include "Player_SpotLight.h"
#include "SunLight.h"
#include "Mirror.h"
#include "Free_Cam.h"
#include "QuarterView_Cam.h"
#include "Bullet.h"
#include "Weapon.h"
#include "TargetDummy.h"
#include "Little_Duck.h"
#include "Bullet_Manager.h"
#include "Wolf.h"
#include "DeadBox.h"
#include "LootBox.h"
#include "ItemBox_Manager.h"
#include "Inven.h"
#include "Client_Func.h"
#include "LevelTrigger.h"
#include "Door_Swing.h"

CLevel_ZeroZone::CLevel_ZeroZone(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
    :CLevel{ pDevice,pContext }
{
}

HRESULT CLevel_ZeroZone::Initialize(void* pArg)
{
    if (FAILED(__super::Initialize()))
        return E_FAIL;

    CGameInstance::Get().Set_LayerActive(ETOUI(LEVEL::STATIC), L"Layer_Static", true);
    if (nullptr != pArg)
    {
        auto pDesc = static_cast<LEVELZEROZONE_DESC*>(pArg);
        auto pPlayer = static_pointer_cast<CPlayer>(CGameInstance::Get().Find_GameObject(ETOUI(LEVEL::STATIC), L"Layer_Static", GO::Player));
        pPlayer->Get_Transform()->Set_State(STATE::POSITION, XMVectorSet(pDesc->vPlayerStartPos.x, 0.f, pDesc->vPlayerStartPos.z, 1.f));
        pPlayer->Change_Navigation(LEVEL::ZEROZONE, Proto::ZeroZone_Navigation);
    }
    

    SetWindowText(g_hWnd, L"GamePlay_Level");
    if(FAILED(Ready_Layer_BackGround(TEXT("Layer_BackGround"))))
        return E_FAIL;
    if(FAILED(Ready_Layer_GameObject(TEXT("Layer_GameObject"))))
        return E_FAIL;
    if (FAILED(Ready_Layer_Camera(TEXT("Layer_Camera"))))
        return E_FAIL;
    if(FAILED(Load_Scene_Instanced(TEXT("../../../Resource/SceneData/ZeroZone.map"),ETOUI(LEVEL::ZEROZONE),TEXT("Layer_GameObject"))))
        return E_FAIL;

    return S_OK;
}

void CLevel_ZeroZone::Update(f32_t fDeltaTime)
{
    __super::Update(fDeltaTime);

    auto Player = CGameInstance::Get().Find_GameObject(ETOUI(LEVEL::STATIC), TEXT("Layer_Static"), GO::Player);
    if (nullptr == Player)
        return;
    auto pBulletManager = dynamic_pointer_cast<CBullet_Manager>(CGameInstance::Get().Find_GameObject(ETOUI(LEVEL::STATIC), TEXT("Layer_Static"), GO::Bullet_Manager));
    if (nullptr == pBulletManager)
        return;
    auto Weapon = dynamic_pointer_cast<CPlayer>(Player)->Get_Weapon();
    auto GamePlayLevelObjects = CGameInstance::Get().Get_GameObjects(ETOUI(LEVEL::ZEROZONE), TEXT("Layer_GameObject"));

    vector<shared_ptr<CGameObject>> Weapons;
    CGameInstance::Get().Get_PartObjects(ETOUI(LEVEL::ZEROZONE), TEXT("Layer_GameObject"), TEXT("Part_Weapon"), Weapons);

    shared_ptr<CCollider> pCollider;
    vector<shared_ptr<CGameObject>> Objects;

    const f32_t fCullRadius = 30.f;
    const f32_t fCullRadiusSq = fCullRadius * fCullRadius;
    vector_t vPlayerPos = Player->Get_Transform()->Get_State(STATE::POSITION);

    for (auto& [strName, GamePlayLevelObject] : *GamePlayLevelObjects)
    {
        vector_t vPos = GamePlayLevelObject->Get_Transform()->Get_State(STATE::POSITION);
        if (XMVectorGetX(XMVector3LengthSq(vPos - vPlayerPos)) <= fCullRadiusSq 
            && SUCCEEDED(GamePlayLevelObject->Get_Component(pCollider))
            && true == pCollider->Get_Active())
            Objects.push_back(GamePlayLevelObject);
    }
    Objects.push_back(Player);

    uint32_t iWeaponCnt = {1};
    for (const auto& pWeapon : Weapons)
    {
        if (SUCCEEDED(pWeapon->Get_Component(pCollider)))
        {
            iWeaponCnt++;
            Objects.push_back(pWeapon);
        }
    }

    Objects.push_back(Weapon);
    Process_Collision(Objects);
    
    for(uint32_t i=0;i<iWeaponCnt;++i)
        Objects.pop_back();

    pBulletManager->Check_Collision(Objects);

    //Process_Collision(*StaticObjects,*GamePlayLevelObjects);
}

HRESULT CLevel_ZeroZone::Render()
{
    if (FAILED(__super::Render()))
        return E_FAIL;
    return S_OK;
}

bool_t CLevel_ZeroZone::Spawn_Special(const MAPFILE_ENTRY& Entry, uint32_t iLevelIndex, const wstring_t& strLayerTag)
{
    auto pPlayer = CGameInstance::Get().Find_GameObject(ETOUI(LEVEL::STATIC), TEXT("Layer_Static"), GO::Player);
    shared_ptr<CNavigation> pPlayerNavigation = { nullptr };
    pPlayer->Get_Component(pPlayerNavigation);
    auto pPlayerTransform = pPlayer->Get_Transform();

    auto pInven = dynamic_pointer_cast<CInven>(CGameInstance::Get().Find_GameObject(ETOUI(LEVEL::STATIC), TEXT("Layer_Static"), GO::Inven));
    auto pItemBox_Manager = dynamic_pointer_cast<CItemBox_Manager>(CGameInstance::Get().Find_GameObject(ETOUI(LEVEL::ZEROZONE), TEXT("Layer_GameObject"), GO::ItemBox_Manager));

    const wstring_t strPath = Entry.strModelPath;

    if (wstring_t::npos != strPath.find(Proto::Model_SandBag))
    {
        return Spawn_SpecialObject(Entry, iLevelIndex, strLayerTag, Proto::Model_SandBag, Proto::Obj_SandBag);
    }

    else if (wstring_t::npos != strPath.find(Proto::Model_Gate_Fabric) || wstring_t::npos != strPath.find(Proto::Model_Gate_LabGate))
    {
        CDoor_Swing::DOOR_SWING_DESC Desc{};
        
        Desc.fDegreeRotPerSec = 180.f;
        Desc.strOptionTag = TEXT("»óÈ£ÀÛ¿ë");
        Desc.pInven = pInven;
        Desc.strModelPath = strPath;
        return Spawn_SpecialObject(Entry, iLevelIndex, strLayerTag, strPath, Proto::Obj_Door_Swing, &Desc);
    }

    else if (wstring_t::npos != strPath.find(Proto::Model_Wolf))
    {
        CWolf::WOLF_DESC Desc{};
        Desc.fSpeedPerSec = 3.f;
        Desc.fDegreeRotPerSec = 180.f;
        Desc.pTargetNavigation = pPlayerNavigation;
        Desc.pTargetTransform = pPlayerTransform;
        Desc.pInven = pInven;

        return Spawn_SpecialObject(Entry, iLevelIndex, strLayerTag, Proto::Model_Wolf, Proto::Obj_Wolf, &Desc);
    }
    else if (wstring_t::npos != strPath.find(Proto::Model_LittleDuck))
    {
        CLittle_Duck::LITTLEDUCK_DESC Desc{};
        Desc.pBodyTag = Proto::Model_LittleDuck;
        Desc.pArmorTag = Proto::Model_Armor_LV3;
        Desc.pWeaponTag = Proto::Model_Weapon_AK47;
        Desc.pHandBone = "Hand.R";
        Desc.fDegreeRotPerSec = 180.f;
        Desc.fSpeedPerSec = 5.f;
        Desc.pTargetNavigation = pPlayerNavigation;
        Desc.pTargetTransform = pPlayerTransform;
        Desc.pName = TEXT("²¿¸¶´ö");
        Desc.eDeadBox_Type = CDeadBox::DEADBOX_TYPE::BOX;
        Desc.pInven = pInven;

        return Spawn_SpecialObject(Entry, iLevelIndex, strLayerTag, Proto::Model_LittleDuck, Proto::Obj_LittleDuck, &Desc);
    }
    else if (wstring_t::npos != strPath.find(Proto::Model_Scav))
    {
        CLittle_Duck::LITTLEDUCK_DESC Desc{};
        Desc.pBodyTag = Proto::Model_Scav;
        Desc.pWeaponTag = Proto::Model_Weapon_PM;
        Desc.pHandBone = "CF_wingR_Wings.L_1";
        Desc.vWeaponOffset = { -0.0107f, 0.3619f, -0.2599f };
        Desc.fDegreeRotPerSec = 180.f;
        Desc.fSpeedPerSec = 5.f;
        Desc.pTargetNavigation = pPlayerNavigation;
        Desc.pTargetTransform = pPlayerTransform;
        Desc.pName = TEXT("³Õ¸¶²Û");
        Desc.pInven = pInven;

        return Spawn_SpecialObject(Entry, iLevelIndex, strLayerTag, Proto::Model_Scav, Proto::Obj_LittleDuck, &Desc);
    }
    else if (wstring_t::npos != strPath.find(Proto::Model_LightMan))
    {
        CLittle_Duck::LITTLEDUCK_DESC Desc{};
        Desc.pBodyTag = Proto::Model_LightMan;
        Desc.pWeaponTag = Proto::Model_Weapon_Axe;
        Desc.eWeaponType = ITEM_TYPE::MELEE;
        Desc.pHandBone = "CF_wingR_Wings.L_1";
        Desc.vWeaponOffset = { -0.0107f, 0.3619f, -0.2599f };
        Desc.fDegreeRotPerSec = 180.f;
        Desc.fSpeedPerSec = 5.f;
        Desc.pTargetNavigation = pPlayerNavigation;
        Desc.pTargetTransform = pPlayerTransform;
        Desc.pName = TEXT("¶óÀÌÆ®¸Ç");
        Desc.eDeadBox_Type = CDeadBox::DEADBOX_TYPE::BOX;
        Desc.pInven = pInven;

        return Spawn_SpecialObject(Entry, iLevelIndex, strLayerTag, Proto::Model_LightMan, Proto::Obj_LittleDuck, &Desc);
    }

    else if (wstring_t::npos != strPath.find(Proto::Model_ScavRage))
    {
        CLittle_Duck::LITTLEDUCK_DESC Desc{};
        Desc.pBodyTag = Proto::Model_ScavRage;
        Desc.pWeaponTag = Proto::Model_Weapon_ButcherKnige;
        Desc.eWeaponType = ITEM_TYPE::MELEE;
        Desc.pHandBone = "CF_wingR_Wings.L_1";
        Desc.vWeaponOffset = { -0.0107f, 0.3619f, -0.2599f };
        Desc.fDegreeRotPerSec = 180.f;
        Desc.fSpeedPerSec = 5.f;
        Desc.pTargetNavigation = pPlayerNavigation;
        Desc.pTargetTransform = pPlayerTransform;
        Desc.pName = TEXT("ÆøÁÖ ³Õ¸¶²Û");
        Desc.pInven = pInven;

        return Spawn_SpecialObject(Entry, iLevelIndex, strLayerTag, Proto::Model_ScavRage, Proto::Obj_LittleDuck, &Desc);
    }

    else if (wstring_t::npos != strPath.find(Proto::Model_Usec))
    {
        CLittle_Duck::LITTLEDUCK_DESC Desc{};
        Desc.pBodyTag = Proto::Model_Usec;
        Desc.pArmorTag = Proto::Model_Armor_LV2;
        Desc.pWeaponTag = Proto::Model_Weapon_M700;
        Desc.pHandBone = "CF_wingR_DuckGlove";
        Desc.vWeaponOffset = { 0.1286f, 0.0109f, 0.0248f };
        Desc.fDegreeRotPerSec = 180.f;
        Desc.fSpeedPerSec = 5.f;
        Desc.pTargetNavigation = pPlayerNavigation;
        Desc.pTargetTransform = pPlayerTransform;
        Desc.pName = TEXT("¿ëº´");
        Desc.eDeadBox_Type = CDeadBox::DEADBOX_TYPE::BOX;
        Desc.pInven = pInven;

        return Spawn_SpecialObject(Entry, iLevelIndex, strLayerTag, Proto::Model_Usec, Proto::Obj_LittleDuck, &Desc);
    }

    else if (wstring_t::npos != strPath.find(Proto::Model_LootBox_Crate))
    {
        vector<shared_ptr<ITEM>> LootItems;        
        Make_Cratebox(LootItems);

        CLootBox::LOOTBOX_DESC Desc = {};
        Desc.strOptionTag = TEXT("»óÀÚ");
        Desc.LootItems = LootItems;
        Desc.pInven = pInven;
        Desc.fPosX = Entry.vPosition.x;
        Desc.fPosY = Entry.vPosition.y;
        Desc.fPosZ = Entry.vPosition.z;

        auto pItemBox = static_pointer_cast<CItemBox>(Spawn_LootBox(Entry, iLevelIndex, strLayerTag, &Desc));
        pItemBox_Manager->Add_DeadBox(pItemBox);
        return false;
    }

    else if (wstring_t::npos != strPath.find(Proto::Model_LootBox_Toolbox))
    {
        vector<shared_ptr<ITEM>> LootItems;
        Make_Toolbox(LootItems);

        CLootBox::LOOTBOX_DESC Desc = {};
        Desc.strOptionTag = TEXT("°ø±¸ÇÔ");
        Desc.LootItems = LootItems;
        Desc.pInven = pInven;
        Desc.fPosX = Entry.vPosition.x;
        Desc.fPosY = Entry.vPosition.y;
        Desc.fPosZ = Entry.vPosition.z;

        auto pItemBox = static_pointer_cast<CItemBox>(Spawn_LootBox(Entry, iLevelIndex, strLayerTag, &Desc));
        pItemBox_Manager->Add_DeadBox(pItemBox);
        return false;
    }

    else if (wstring_t::npos != strPath.find(Proto::Model_LootBox_Food))
    {
        vector<shared_ptr<ITEM>> LootItems;
        Make_Foodbox(LootItems);

        CLootBox::LOOTBOX_DESC Desc = {};
        Desc.strOptionTag = TEXT("À½½Ä »óÀÚ");
        Desc.LootItems = LootItems;
        Desc.pInven = pInven;
        Desc.fPosX = Entry.vPosition.x;
        Desc.fPosY = Entry.vPosition.y;
        Desc.fPosZ = Entry.vPosition.z;

        auto pItemBox = static_pointer_cast<CItemBox>(Spawn_LootBox(Entry, iLevelIndex, strLayerTag, &Desc));
        pItemBox_Manager->Add_DeadBox(pItemBox);
        return false;
    }
    return false;
}


HRESULT CLevel_ZeroZone::Ready_Layer_BackGround(const tchar_t* pLayerTag)
{
    if (FAILED(CGameInstance::Get().Add_GameObject(ETOUI(LEVEL::ZEROZONE), Proto::Obj_SkyBox,
        ETOUI(LEVEL::ZEROZONE), pLayerTag, GO::SkyBox)))
        return E_FAIL;
    return S_OK;
}

HRESULT CLevel_ZeroZone::Ready_Layer_GameObject(const tchar_t* pLayerTag)
{
    auto pPlayer = static_pointer_cast<CPlayer>(CGameInstance::Get().Find_GameObject(ETOUI(LEVEL::STATIC), TEXT("Layer_Static"), GO::Player));

    CHill::HILL_DESC Hill_Desc{};
    Hill_Desc.iLevelIndex = ETOUI(LEVEL::ZEROZONE);
    Hill_Desc.strModelPath = TEXT("Duckov_Extract/Terrain/Terrain_GroundZero_Crop/height_321x321_16bit.raw");  // ÁöÇü ¹öÆÛ + ³ôÀÌ¸Ê
    Hill_Desc.strTexturePath = TEXT("Duckov_Extract/Terrain/Terrain_GroundZero_Crop/splat_0.png");            // È¥ÇÕ¸Ê
    Hill_Desc.strLayerPath = TEXT("Duckov_Extract/Terrain/Terrain_GroundZero_Crop/Layer%d.png");              // ·¹ÀÌ¾î
    if (FAILED(CGameInstance::Get().Add_GameObject(ETOUI(LEVEL::ZEROZONE), Proto::Obj_Hill,
        ETOUI(LEVEL::ZEROZONE), pLayerTag, GO::Hill, &Hill_Desc)))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Add_GameObject(ETOUI(LEVEL::ZEROZONE), Proto::Obj_Fog,
        ETOUI(LEVEL::ZEROZONE), pLayerTag, GO::Fog)))
        return E_FAIL;

    CItemBox_Manager::ITEMBOXMANAGER_DESC pDeadBoxManagerDESC = {};
    pDeadBoxManagerDESC.pPlayerTransform = pPlayer->Get_Transform();
    if (FAILED(CGameInstance::Get().Add_GameObject(ETOUI(LEVEL::ZEROZONE), Proto::Obj_ItemBox_Manager,
        ETOUI(LEVEL::ZEROZONE), pLayerTag, GO::ItemBox_Manager,&pDeadBoxManagerDESC)))
        return E_FAIL;

    //CMirror::MIRROR_DESC Mirror_Desc{};
    //Mirror_Desc.fPosX = 50.2f;
    //Mirror_Desc.fPosY = 0.f;
    //Mirror_Desc.fPosZ = -180.2f;
    //
    //if (FAILED(CGameInstance::Get().Add_GameObject(ETOUI(LEVEL::ZEROZONE), Proto::Obj_Mirror,
    //    ETOUI(LEVEL::ZEROZONE), pLayerTag, GO::Mirror, &Mirror_Desc)))
    //    return E_FAIL;
    //
    //auto pMirror = CGameInstance::Get().Find_GameObject(ETOUI(LEVEL::ZEROZONE), pLayerTag, GO::Mirror);
    //CGameInstance::Get().Set_Mirror(pMirror);    

    CLevelTrigger::LEVELTRIGGER_DESC LevelTrigger_Desc = {};

    LevelTrigger_Desc.eNextLevel = LEVEL::BASE;
    LevelTrigger_Desc.vNextPlayerPos = { -4.89f,0.f,-53.221f };
    LevelTrigger_Desc.fPosX = { 57.363f };
    LevelTrigger_Desc.fPosY = { -1.508f };
    LevelTrigger_Desc.fPosZ = { -215.232f };
    LevelTrigger_Desc.strOptionName = TEXT("º¡Ä¿ µé¾î°¡±â");

    if (FAILED(CGameInstance::Get().Add_GameObject(ETOUI(LEVEL::ZEROZONE), Proto::Obj_LevelTrigger,
        ETOUI(LEVEL::ZEROZONE), pLayerTag, GO::LevelTrigger, &LevelTrigger_Desc)))
        return E_FAIL;

    LevelTrigger_Desc = {};

    LevelTrigger_Desc.eNextLevel = LEVEL::LAB_1;
    LevelTrigger_Desc.vNextPlayerPos = { -4.89f,0.f, -53.221f };
    LevelTrigger_Desc.fPosX = { -125.184f };
    LevelTrigger_Desc.fPosY = { -0.007f };
    LevelTrigger_Desc.fPosZ = { -265.199f };
    LevelTrigger_Desc.strOptionName = TEXT("¿¬±¸½Ç µé¾î°¡±â");

    if (FAILED(CGameInstance::Get().Add_GameObject(ETOUI(LEVEL::ZEROZONE), Proto::Obj_LevelTrigger,
        ETOUI(LEVEL::ZEROZONE), pLayerTag, GO::LevelTrigger + to_wstring(1), &LevelTrigger_Desc)))
        return E_FAIL;


    auto pPlayer_PointLight = CPlayer_PointLight::Create(m_pDevice, m_pContext);
    pPlayer_PointLight->SetPlayer(pPlayer);
    CGameInstance::Get().AddLight(L"Player_PointLight", pPlayer_PointLight);

    auto pPlayer_SpotLight = CPlayer_SpotLight::Create(m_pDevice, m_pContext);
    pPlayer_SpotLight->SetPlayer(pPlayer);
    CGameInstance::Get().AddLight(L"Player_SpotLight", pPlayer_SpotLight);

    auto SunLight = CSunLight::Create(m_pDevice, m_pContext);
    CGameInstance::Get().AddLight(L"SunLight", SunLight);

    return S_OK;
}

HRESULT CLevel_ZeroZone::Ready_Layer_Camera(const tchar_t* pLayerTag)
{
    CQuarterView_Cam::CAMERA_QUATER_DESC         CameraDesc{};
    CameraDesc.fDegreeRotPerSec = 180.f;
    CameraDesc.fSpeedPerSec = 20.f;
    CameraDesc.vEye = float4_t(-10.f, 10.f, -10.f, 1.f);
    CameraDesc.vAt = float4_t(0.f, 0.f, 0.f, 1.f);
    CameraDesc.fFovy = 20.f;
    CameraDesc.fNear = 0.3f;
    CameraDesc.fFar = 300.f;

    if (FAILED(CGameInstance::Get().Add_GameObject(ETOUI(LEVEL::ZEROZONE), Proto::Obj_QuaterViewCam,
        ETOUI(LEVEL::ZEROZONE), pLayerTag, GO::QuaterViewCam, &CameraDesc)))
        return E_FAIL;

    auto pQuaterViewCam = dynamic_pointer_cast<CQuarterView_Cam>(CGameInstance::Get().Find_GameObject(ETOUI(LEVEL::ZEROZONE), pLayerTag, GO::QuaterViewCam));
    CGameInstance::Get().Add_Camera(CAMERA::QUARTERVIEW, pQuaterViewCam);
    CGameInstance::Get().Set_MainCamera(CAMERA::QUARTERVIEW);
    return S_OK;
}

shared_ptr<CLevel_ZeroZone> CLevel_ZeroZone::Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext, void* pArg)
{
    auto pInstance = shared_ptr<CLevel_ZeroZone>(new CLevel_ZeroZone(pDevice, pContext));
    if (FAILED(pInstance->Initialize(pArg)))
        pInstance.reset();

    return pInstance;
}