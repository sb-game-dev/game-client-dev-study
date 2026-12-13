#include "LootBox.h"
#include "InteractBigCircle.h"
#include "InteractSmallCircle.h"
#include "SelectOption.h"
#include "Inven.h"

CLootBox::CLootBox(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
    :CContainerObject(pDevice, pContext)
{
}

HRESULT CLootBox::Initialize_Prototype()
{
    if (FAILED(__super::Initialize_Prototype()))
        return E_FAIL;
    return S_OK;
}

HRESULT CLootBox::Initialize(void* pArg)
{
    if (FAILED(__super::Initialize(pArg)))
        return E_FAIL;

    m_pLootItems = make_shared<vector<shared_ptr<ITEM>>>();

    if (nullptr != pArg)
    {
        auto        pDesc = static_cast<CLootBox::LOOTBOX_DESC*>(pArg);

        m_pInven = pDesc->pInven;
        m_strOptionTag = pDesc->strOptionTag;

        for (const auto& pItem : pDesc->LootItems)
            m_pLootItems->push_back(pItem);
    }

    if (FAILED(Ready_PartObjects()))
        return E_FAIL;
    return S_OK;
}

void CLootBox::Priority_Update(f32_t fDeltaTime)
{
    __super::Priority_Update(fDeltaTime);
}

void CLootBox::Update(f32_t fDeltaTime)
{
    __super::Update(fDeltaTime);

}
void CLootBox::Late_Update(f32_t fDeltaTime)
{
    __super::Late_Update(fDeltaTime);

    auto pSelectOption = m_pSelecOption.lock();
    auto pInven = m_pInven.lock();
    if (nullptr == pSelectOption || nullptr == pInven)
        return;
    switch (pSelectOption->Get_ConfirmedIndex())
    {
    case 0: // 루트박스 태그
        if (false == pInven->Is_Open())
            pInven->Set_LootOpen(m_pLootItems, m_strOptionTag);
        break;
    default:
        break;
    }

}

HRESULT CLootBox::Render()
{
    if (FAILED(__super::Render()))
        return E_FAIL;
    return S_OK;
}

HRESULT CLootBox::Ready_PartObjects()
{
    auto pPlayerTransform = CGameInstance::Get().Find_GameObject(ETOUI(LEVEL::STATIC), TEXT("Layer_Static"), GO::Player)->Get_Transform();

    CInteractBigCircle::INTERATCBIGCIRCLE_DESC     BCDesc{};
    BCDesc.pParentTransformCom = m_pTransformCom;
    BCDesc.pPlayerTransform = pPlayerTransform;
    BCDesc.pInven = m_pInven.lock();

    if (FAILED(__super::Add_PartObject(m_iLevelIndex, Proto::Obj_InteractBigCircle,
        TEXT("Part_BigCircle"), &BCDesc)))
        return E_FAIL;

    CInteractSmallCircle::INTERATCSMALLCIRCLE_DESC     SCDesc{};
    SCDesc.pParentTransformCom = m_pTransformCom;
    SCDesc.pPlayerTransform = pPlayerTransform;
    SCDesc.pInven = m_pInven.lock();

    if (FAILED(__super::Add_PartObject(m_iLevelIndex, Proto::Obj_InteractSmallCircle,
        TEXT("Part_SmallCircle"), &SCDesc)))
        return E_FAIL;

    vector<wstring_t> Options;
    Options.push_back(m_strOptionTag);

    CSelectOption::SELECTOPTION_DESC     SelectOption_Desc{};
    SelectOption_Desc.pParentTransformCom = m_pTransformCom;
    SelectOption_Desc.pPlayerTransform = pPlayerTransform;
    SelectOption_Desc.Options = Options;
    SelectOption_Desc.pInven = m_pInven.lock();

    if (FAILED(__super::Add_PartObject(m_iLevelIndex, Proto::Obj_SelectOption,
        TEXT("Part_SelectOption"), &SelectOption_Desc)))
        return E_FAIL;
    m_pSelecOption = static_pointer_cast<CSelectOption>(Find_PartObect(TEXT("Part_SelectOption")));
    return S_OK;
}

shared_ptr<CLootBox> CLootBox::Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
{
    auto pInstance = shared_ptr<CLootBox>(new CLootBox(pDevice, pContext));

    if (FAILED(pInstance->Initialize_Prototype()))
    {
        MSG_BOX("Create Failed : CLootBox");
        pInstance.reset();
    }
    return pInstance;
}

shared_ptr<CPrototype> CLootBox::Clone(void* pArg)
{
    auto pInstance = shared_ptr<CLootBox>(new CLootBox(*this));

    if (FAILED(pInstance->Initialize(pArg)))
    {
        MSG_BOX("Clone Failed : CLootBox");
        pInstance.reset();
    }
    return pInstance;
}
