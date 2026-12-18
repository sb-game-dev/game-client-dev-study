#include "ItemBox_Manager.h"
#include "Inven.h"
#include "Player.h"

CItemBox_Manager::CItemBox_Manager(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
	:CGameObject{pDevice,pContext}
{
}

HRESULT CItemBox_Manager::Initialize_Prototype()
{
	if (FAILED(__super::Initialize_Prototype()))
		return E_FAIL;
	return S_OK;
}

HRESULT CItemBox_Manager::Initialize(void* pArg)
{
	if (FAILED(__super::Initialize(pArg)))
		return E_FAIL;
    if (nullptr != pArg)
    {
        auto pDesc = static_cast<ITEMBOXMANAGER_DESC*>(pArg);
		m_pPlayerTransform = pDesc->pPlayerTransform;
    }
	return S_OK;
}

void CItemBox_Manager::Priority_Update(f32_t fDeltaTime)
{
	__super::Priority_Update(fDeltaTime);

}

void CItemBox_Manager::Update(f32_t fDeltaTime)
{
	__super::Update(fDeltaTime);
}

void CItemBox_Manager::Late_Update(f32_t fDeltaTime)
{
    __super::Late_Update(fDeltaTime);

    auto pPlayerTransform = m_pPlayerTransform.lock();
    if (nullptr == pPlayerTransform)
        return;
    auto pPlayer = static_pointer_cast<CPlayer>(pPlayerTransform->Get_Owner().lock());

    if (CPlayer::PLAYER_STATE::CARRY == pPlayer->Get_State())
        return;
    vector_t vPlayerPos = pPlayerTransform->Get_State(STATE::POSITION);


    constexpr f32_t fInteractDistSq = 3.f * 3.f;
    f32_t fMinDistSq = fInteractDistSq;
    shared_ptr<CItemBox> pCloseItemBox = nullptr;

    for (const auto& pItemBox : m_ItemBoxes)
    {
        auto vDeadBoxPos = pItemBox->Get_Transform()->Get_State(STATE::POSITION);
        f32_t fDistSq = XMVectorGetX(XMVector3LengthSq(vPlayerPos - vDeadBoxPos));
        if (fDistSq < fMinDistSq)
        {
            fMinDistSq = fDistSq;
            pCloseItemBox = pItemBox;
        }
    }

    auto pPrev = m_pFocusedItemBox.lock();
    if (pPrev == pCloseItemBox)
        return;

    if (pPrev)
        pPrev->Set_InteractiveUIActive(false);
    if (pCloseItemBox)
        pCloseItemBox->Set_InteractiveUIActive(true);
    m_pFocusedItemBox = pCloseItemBox;
}

HRESULT CItemBox_Manager::Render()
{
	return S_OK;
}

shared_ptr<CItemBox_Manager> CItemBox_Manager::Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
{
	auto pInstance = shared_ptr<CItemBox_Manager>(new CItemBox_Manager(pDevice,pContext));

	if (FAILED(pInstance->Initialize_Prototype()))
	{
		MSG_BOX("Create Failed : CItemBox_Manager");
		pInstance.reset();
	}
	return pInstance;
}

shared_ptr<CPrototype> CItemBox_Manager::Clone(void* pArg)
{
	auto pInstance = shared_ptr<CItemBox_Manager>(new CItemBox_Manager(*this));

	if (FAILED(pInstance->Initialize(pArg)))
	{
		MSG_BOX("Clone Failed : CItemBox_Manager");
		pInstance.reset();
	}
	return pInstance;
}
