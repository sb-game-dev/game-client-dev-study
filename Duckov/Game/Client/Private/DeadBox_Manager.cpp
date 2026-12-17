#include "DeadBox_Manager.h"
#include "Inven.h"
#include "Player.h"

CDeadBox_Manager::CDeadBox_Manager(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
	:CGameObject{pDevice,pContext}
{
}

HRESULT CDeadBox_Manager::Initialize_Prototype()
{
	if (FAILED(__super::Initialize_Prototype()))
		return E_FAIL;
	return S_OK;
}

HRESULT CDeadBox_Manager::Initialize(void* pArg)
{
	if (FAILED(__super::Initialize(pArg)))
		return E_FAIL;
    if (nullptr != pArg)
    {
        auto pDesc = static_cast<DEADBOXMANAGER_DESC*>(pArg);
		m_pPlayerTransform = pDesc->pPlayerTransform;
    }
	return S_OK;
}

void CDeadBox_Manager::Priority_Update(f32_t fDeltaTime)
{
	__super::Priority_Update(fDeltaTime);

}

void CDeadBox_Manager::Update(f32_t fDeltaTime)
{
	__super::Update(fDeltaTime);
}

void CDeadBox_Manager::Late_Update(f32_t fDeltaTime)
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
    shared_ptr<CDeadBox> pCloseDeadBox = nullptr;

    for (const auto& pDeadBox : m_DeadBoxes)
    {
        auto vDeadBoxPos = pDeadBox->Get_Transform()->Get_State(STATE::POSITION);
        f32_t fDistSq = XMVectorGetX(XMVector3LengthSq(vPlayerPos - vDeadBoxPos));
        if (fDistSq < fMinDistSq)
        {
            fMinDistSq = fDistSq;
            pCloseDeadBox = pDeadBox;
        }
    }

    auto pPrev = m_pFocusedDeadBox.lock();
    if (pPrev == pCloseDeadBox)
        return;

    if (pPrev)
        pPrev->Set_InteractiveUIActive(false);
    if (pCloseDeadBox)
        pCloseDeadBox->Set_InteractiveUIActive(true);
    m_pFocusedDeadBox = pCloseDeadBox;
}

HRESULT CDeadBox_Manager::Render()
{
	return S_OK;
}

shared_ptr<CDeadBox_Manager> CDeadBox_Manager::Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
{
	auto pInstance = shared_ptr<CDeadBox_Manager>(new CDeadBox_Manager(pDevice,pContext));

	if (FAILED(pInstance->Initialize_Prototype()))
	{
		MSG_BOX("Create Failed : CDeadBox_Manager");
		pInstance.reset();
	}
	return pInstance;
}

shared_ptr<CPrototype> CDeadBox_Manager::Clone(void* pArg)
{
	auto pInstance = shared_ptr<CDeadBox_Manager>(new CDeadBox_Manager(*this));

	if (FAILED(pInstance->Initialize(pArg)))
	{
		MSG_BOX("Clone Failed : CDeadBox_Manager");
		pInstance.reset();
	}
	return pInstance;
}
