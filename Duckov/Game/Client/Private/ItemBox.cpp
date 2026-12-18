#include "ItemBox.h"
#include "InteractBigCircle.h"
#include "InteractSmallCircle.h"
#include "SelectOption.h"
#include "Inven.h"

CItemBox::CItemBox(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
    :CContainerObject(pDevice, pContext)
{
}

HRESULT CItemBox::Initialize_Prototype()
{
    if (FAILED(__super::Initialize_Prototype()))
        return E_FAIL;
    return S_OK;
}

HRESULT CItemBox::Initialize(void* pArg)
{
    if (FAILED(__super::Initialize(pArg)))
        return E_FAIL;

    m_pLootItems = make_shared<vector<shared_ptr<ITEM>>>();

    if (nullptr != pArg)
    {
        auto        pDesc = static_cast<CItemBox::ITEMBOX_DESC*>(pArg);

        m_pInven = pDesc->pInven;

        for (const auto& pItem : pDesc->LootItems)
            m_pLootItems->push_back(pItem);
    }

    return S_OK;
}

void CItemBox::Priority_Update(f32_t fDeltaTime)
{
    __super::Priority_Update(fDeltaTime);
}

void CItemBox::Update(f32_t fDeltaTime)
{
    __super::Update(fDeltaTime);

}
void CItemBox::Late_Update(f32_t fDeltaTime)
{
    __super::Late_Update(fDeltaTime);
}

HRESULT CItemBox::Render()
{
    if (FAILED(__super::Render()))
        return E_FAIL;
    return S_OK;
}

void CItemBox::Set_InteractiveUIActive(bool_t bFlag)
{
    auto pSelecOption = m_pSelecOption.lock();
    if (nullptr != pSelecOption)
        pSelecOption->Set_Active(bFlag);
}

shared_ptr<CItemBox> CItemBox::Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
{
    auto pInstance = shared_ptr<CItemBox>(new CItemBox(pDevice, pContext));

    if (FAILED(pInstance->Initialize_Prototype()))
    {
        MSG_BOX("Create Failed : CItemBox");
        pInstance.reset();
    }
    return pInstance;
}

shared_ptr<CPrototype> CItemBox::Clone(void* pArg)
{
    auto pInstance = shared_ptr<CItemBox>(new CItemBox(*this));

    if (FAILED(pInstance->Initialize(pArg)))
    {
        MSG_BOX("Clone Failed : CItemBox");
        pInstance.reset();
    }
    return pInstance;
}
