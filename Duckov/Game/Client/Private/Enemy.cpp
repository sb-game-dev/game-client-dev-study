#include "Enemy.h"
#include "Body_TargetDummy.h"
#include "Helmet_TargetDummy.h"
#include "Armor_TargetDummy.h"
#include "Armor.h"
#include "Hill.h"
#include "UI_HpBar.h"
#include "DeadBox.h"
#include "Inven.h"
#include "DeadBox_Manager.h"

CEnemy::CEnemy(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
    :CContainerObject(pDevice, pContext)
{
}

HRESULT CEnemy::Initialize_Prototype()
{
    if (FAILED(__super::Initialize_Prototype()))
        return E_FAIL;
    return S_OK;
}

HRESULT CEnemy::Initialize(void* pArg)
{
    if (FAILED(__super::Initialize(pArg)))
        return E_FAIL;

    if (nullptr != pArg)
    {
        auto        pDesc = static_cast<CEnemy::ENEMY_DESC*>(pArg);

        m_pTargetNavigation = pDesc->pTargetNavigation;
        m_pTargetTransform = pDesc->pTargetTransform;
        m_pInven = pDesc->pInven;
        m_eDeadBox_Type = pDesc->eDeadBox_Type;
        m_pBodyTag = pDesc->pBodyTag;
    }

    return S_OK;
}

void CEnemy::Priority_Update(f32_t fDeltaTime)
{
    __super::Priority_Update(fDeltaTime); 
    m_pTransformCom->Set_State(STATE::POSITION,
        m_pNavigationCom->On_Navigation(m_pTransformCom->Get_State(STATE::POSITION)));
}

void CEnemy::Update(f32_t fDeltaTime)
{
    __super::Update(fDeltaTime);
}
void CEnemy::Late_Update(f32_t fDeltaTime)
{
    __super::Late_Update(fDeltaTime);

    vector_t vCam = CGameInstance::Get().Get_CamPosition();
    vector_t vPos = m_pTransformCom->Get_State(STATE::POSITION);
    if (XMVectorGetX(XMVector3LengthSq(vPos - vCam)) > 100.f * 100.f)
        return;

    if (Is_InFrustum())
        CGameInstance::Get().Add_RenderGroup(RENDERID::PLAYER, dynamic_pointer_cast<CGameObject>(shared_from_this()));
}

HRESULT CEnemy::Render()
{
    if (FAILED(__super::Render()))
        return E_FAIL;
    m_pCube_Collider->Render_Collider(float4_t(0.f, 1.f, 0.f, 1.f));
    return S_OK;
}

void CEnemy::TriggerEnter(shared_ptr<class CCollider> pOtherCollider)
{
    if (m_eMonster_State != MONSTER_STATE::ATTACK)
        return;

    if (false == m_pCube_Collider->Get_Active())
        return;
    auto pOtherObject = pOtherCollider->Get_Owner().lock();

    for (auto pHit_Target : m_Hit_Targets)
    {
        if (pHit_Target.lock() == pOtherObject)
            return;
    }
    pOtherObject->Take_Damage(m_tDamageDesc);
    m_Hit_Targets.push_back(pOtherObject);
}

void CEnemy::Take_Damage(const DAMAGE_DESC& Desc)
{
    if (m_fHP < 0)
        return;

    m_fHP -= Desc.fDamage;
    m_pHpBar->Initialize_HitAnimation();
    for (const auto& pPartObject : m_PartObjects)
        pPartObject.second->Set_Hit();
    if (m_fHP <= 0)
    {
        Create_DeadBox();
        Set_Dead();
    }
}

void CEnemy::Make_DeadBoxItem(vector<shared_ptr<ITEM>>& LootItems)
{
    if (wcscmp(m_pBodyTag, Proto::Model_LittleDuck) == 0)
    {
        auto pGun = make_shared<GUN>();
        CInven::Make_Item(pGun, ITEM_TYPE::GUN, Proto::Model_Weapon_AK47, ITEM_ID::S_AK74_LV_2, 2, 1, 1, 100, 45);
        LootItems.push_back(pGun);

        auto pArmor = make_shared<ARMOR>();
        pArmor->eSlot = ARMOR_SLOT::BODY;
        CInven::Make_Item(pArmor, ITEM_TYPE::ARMOR, Proto::Model_Armor_LV2, ITEM_ID::ARMORLV2, 2, 1, 1, 100, 45);
        LootItems.push_back(pArmor);

        auto pArmor2 = make_shared<ARMOR>();
        pArmor2->eSlot = ARMOR_SLOT::HEAD;
        CInven::Make_Item(pArmor2, ITEM_TYPE::ARMOR, Proto::Model_Helmet_LV3, ITEM_ID::HELMATLV3, 2, 100, 50);
        LootItems.push_back(pArmor2);
    }
    else if (wcscmp(m_pBodyTag, Proto::Model_Scav) == 0)
    {
        auto pGun = make_shared<GUN>();
        CInven::Make_Item(pGun, ITEM_TYPE::GUN, Proto::Model_Weapon_AK47, ITEM_ID::S_AK74_LV_2, 2, 1, 1, 100, 45);
        LootItems.push_back(pGun);

        auto pArmor = make_shared<ARMOR>();
        pArmor->eSlot = ARMOR_SLOT::BODY;
        CInven::Make_Item(pArmor, ITEM_TYPE::ARMOR, Proto::Model_Armor_LV2, ITEM_ID::ARMORLV2, 2, 1, 1, 100, 45);
        LootItems.push_back(pArmor);

        auto pArmor2 = make_shared<ARMOR>();
        pArmor2->eSlot = ARMOR_SLOT::HEAD;
        CInven::Make_Item(pArmor2, ITEM_TYPE::ARMOR, Proto::Model_Helmet_LV3, ITEM_ID::HELMATLV3, 2, 100, 50);
        LootItems.push_back(pArmor2);
    }
    else if (wcscmp(m_pBodyTag, Proto::Model_ScavRage) == 0)
    {
        auto pGun = make_shared<GUN>();
        CInven::Make_Item(pGun, ITEM_TYPE::GUN, Proto::Model_Weapon_AK47, ITEM_ID::S_AK74_LV_2, 2, 1, 1, 100, 45);
        LootItems.push_back(pGun);

        auto pArmor = make_shared<ARMOR>();
        pArmor->eSlot = ARMOR_SLOT::BODY;
        CInven::Make_Item(pArmor, ITEM_TYPE::ARMOR, Proto::Model_Armor_LV2, ITEM_ID::ARMORLV2, 2, 1, 1, 100, 45);
        LootItems.push_back(pArmor);

        auto pArmor2 = make_shared<ARMOR>();
        pArmor2->eSlot = ARMOR_SLOT::HEAD;
        CInven::Make_Item(pArmor2, ITEM_TYPE::ARMOR, Proto::Model_Helmet_LV3, ITEM_ID::HELMATLV3, 2, 100, 50);
        LootItems.push_back(pArmor2);
    }
    else if (wcscmp(m_pBodyTag, Proto::Model_LightMan) == 0)
    {
        auto pGun = make_shared<GUN>();
        CInven::Make_Item(pGun, ITEM_TYPE::GUN, Proto::Model_Weapon_AK47, ITEM_ID::S_AK74_LV_2, 2, 1, 1, 100, 45);
        LootItems.push_back(pGun);

        auto pArmor = make_shared<ARMOR>();
        pArmor->eSlot = ARMOR_SLOT::BODY;
        CInven::Make_Item(pArmor, ITEM_TYPE::ARMOR, Proto::Model_Armor_LV2, ITEM_ID::ARMORLV2, 2, 1, 1, 100, 45);
        LootItems.push_back(pArmor);

        auto pArmor2 = make_shared<ARMOR>();
        pArmor2->eSlot = ARMOR_SLOT::HEAD;
        CInven::Make_Item(pArmor2, ITEM_TYPE::ARMOR, Proto::Model_Helmet_LV3, ITEM_ID::HELMATLV3, 2, 100, 50);
        LootItems.push_back(pArmor2);
    }
    else if (wcscmp(m_pBodyTag, Proto::Model_Usec) == 0)
    {
        auto pGun = make_shared<GUN>();
        CInven::Make_Item(pGun, ITEM_TYPE::GUN, Proto::Model_Weapon_AK47, ITEM_ID::S_AK74_LV_2, 2, 1, 1, 100, 45);
        LootItems.push_back(pGun);

        auto pArmor = make_shared<ARMOR>();
        pArmor->eSlot = ARMOR_SLOT::BODY;
        CInven::Make_Item(pArmor, ITEM_TYPE::ARMOR, Proto::Model_Armor_LV2, ITEM_ID::ARMORLV2, 2, 1, 1, 100, 45);
        LootItems.push_back(pArmor);

        auto pArmor2 = make_shared<ARMOR>();
        pArmor2->eSlot = ARMOR_SLOT::HEAD;
        CInven::Make_Item(pArmor2, ITEM_TYPE::ARMOR, Proto::Model_Helmet_LV3, ITEM_ID::HELMATLV3, 2, 100, 50);
        LootItems.push_back(pArmor2);
    }
}

HRESULT CEnemy::Ready_PartObjects(const wchar_t* pName)
{
    CUI_HpBar::UIHPBAR_DESC    UI_HpBarDesc{};
    UI_HpBarDesc.pName = pName;
    UI_HpBarDesc.pParentTransformCom = m_pTransformCom;
    if (FAILED(__super::Add_PartObject(ETOUI(LEVEL::STATIC), Proto::Obj_UI_HpBar,
        TEXT("Part_HpBar"), &UI_HpBarDesc)))
        return E_FAIL;
    m_pHpBar = dynamic_pointer_cast<CUI_HpBar>(m_PartObjects[TEXT("Part_HpBar")]);
    return S_OK;
}

void CEnemy::Create_DeadBox()
{
    CDeadBox::DEADBOX_DESC pDesc = {};
    pDesc.eDeadBox_Type = m_eDeadBox_Type;
    pDesc.pInven = m_pInven.lock();

    vector<shared_ptr<ITEM>> LootItems;
    Make_DeadBoxItem(LootItems);

    float3_t vPos = {};
    XMStoreFloat3(&vPos, m_pTransformCom->Get_State(STATE::POSITION));
    pDesc.fPosX = vPos.x;
    pDesc.fPosY = vPos.y;
    pDesc.fPosZ = vPos.z;
    pDesc.LootItmes = LootItems;
    uint32_t iNumDeadBox = {};
    while (CGameInstance::Get().Find_GameObject(m_iLevelIndex, TEXT("Layer_GameObject"), GO::DeadBox + to_wstring(iNumDeadBox)))
    {
        ++iNumDeadBox;
    }
    auto pDeadBox = dynamic_pointer_cast<CDeadBox>(CGameInstance::Get().Clone_Prototype(ETOUI(m_iLevelIndex), Proto::Obj_DeadBox, &pDesc));
    if (nullptr == pDeadBox)
        return;
    pDeadBox->Set_InteractiveUIActive(false);
    CGameInstance::Get().Add_GameObject(m_iLevelIndex, TEXT("Layer_GameObject"), GO::DeadBox + to_wstring(iNumDeadBox), pDeadBox);

    auto pDeadBox_Manager = CGameInstance::Get().Find_GameObject(m_iLevelIndex, TEXT("Layer_GameObject"), GO::DeadBox_Manager);
    if (nullptr == pDeadBox_Manager)
        return;
    static_pointer_cast<CDeadBox_Manager>(pDeadBox_Manager)->Add_DeadBox(pDeadBox);
}

shared_ptr<CPrototype> CEnemy::Clone(void* pArg)
{
    auto pInstance = shared_ptr<CEnemy>(new CEnemy(*this));

    if (FAILED(pInstance->Initialize(pArg)))
    {
        MSG_BOX("Clone Failed : CEnemy");
        pInstance.reset();
    }
    return pInstance;
}
