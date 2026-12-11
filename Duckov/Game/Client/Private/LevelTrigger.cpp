#include "LevelTrigger.h"
#include "Level_Loading.h"
#include "Player.h"
#include "InteractBigCircle.h"

CLevelTrigger::CLevelTrigger(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
	:CContainerObject{ pDevice, pContext }
{
}

HRESULT CLevelTrigger::Initialize_Prototype()
{
	if (FAILED(__super::Initialize_Prototype()))
		return E_FAIL;
	return S_OK;
}

HRESULT CLevelTrigger::Initialize(void* pArg)
{
	if (FAILED(__super::Initialize(pArg)))
		return E_FAIL;
	if (nullptr != pArg)
	{
		auto Desc = static_cast<LEVELTRIGGER_DESC*>(pArg);
		m_eNextLevelID = Desc->eNextLevel;
		m_vNextPlayer_Pos = Desc->vNextPlayerPos;
	}

	if (FAILED(Ready_Components()))
		return E_FAIL;
	if (FAILED(Ready_PartObjects()))
		return E_FAIL;
	return S_OK;
}

void CLevelTrigger::Priority_Update(f32_t fDeltaTime)
{
	__super::Priority_Update(fDeltaTime);
}

void CLevelTrigger::Update(f32_t fDeltaTime)
{
	__super::Update(fDeltaTime);
}

void CLevelTrigger::Late_Update(f32_t fDeltaTime)
{
	__super::Late_Update(fDeltaTime);
}

HRESULT CLevelTrigger::Render()
{
	return S_OK;
}

void CLevelTrigger::TriggerEnter(shared_ptr<class CCollider> pOtherCollider)
{
	auto pOtherGameObject = pOtherCollider->Get_Owner().lock();
	CLevel_Loading::LEVELLOADING_DESC pDesc = {};
	if (dynamic_pointer_cast<CPlayer>(pOtherGameObject))
	{
		pDesc.vPlayerStartPos = m_vNextPlayer_Pos;
		if (FAILED(CGameInstance::Get().Change_Level(static_cast<int>(LEVEL::LOADING), CLevel_Loading::Create(m_pDevice, m_pContext, m_eNextLevelID, &pDesc))))
			return;
	}
	//if (dynamic_pointer_cast<CWeapon>(pOtherGameObject))
	//{
	//	pDesc.vPlayerStartPos = m_vNextPlayer_Pos;
	//	if (FAILED(CGameInstance::Get().Change_Level(static_cast<int>(LEVEL::LOADING), CLevel_Loading::Create(m_pDevice, m_pContext, m_eNextLevelID, &pDesc))))
	//		return;
	//}
	return;
}


HRESULT CLevelTrigger::Ready_Components()
{
	if (FAILED(__super::Add_Component(ETOUI(LEVEL::STATIC), Proto::Cube_Collider,
		TEXT("Com_Cube_Collider"), m_pCube_Collider)))
		return E_FAIL;
	m_pCube_Collider->Set_Extents(float3_t{ 1.f,1.f,1.f });
	return S_OK;
}

HRESULT CLevelTrigger::Ready_PartObjects()
{
	auto pPlayerTransform = CGameInstance::Get().Find_GameObject(ETOUI(LEVEL::STATIC), TEXT("Layer_Static"), GO::Player)->Get_Transform();
	CInteractBigCircle::INTERATCBIGCIRCLE_DESC     BCDesc{};
	BCDesc.pParentTransformCom = m_pTransformCom;
	BCDesc.pPlayerTransform = pPlayerTransform;

	if (FAILED(__super::Add_PartObject(m_iLevelIndex, Proto::Obj_InteractBigCircle,
		TEXT("Part_BigCircle"), &BCDesc)))
		return E_FAIL;
	return S_OK;
}

shared_ptr<CLevelTrigger> CLevelTrigger::Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
{
	auto pInstance = shared_ptr<CLevelTrigger>(new CLevelTrigger(pDevice, pContext));
	if (FAILED(pInstance->Initialize_Prototype()))
	{
		MSG_BOX("Failed to Create : CLevelTrigger");
		pInstance.reset();
	}
	return pInstance;
}

shared_ptr<CPrototype> CLevelTrigger::Clone(void* pArg)
{
	auto pInstance = shared_ptr<CLevelTrigger>(new CLevelTrigger(*this));
	if (FAILED(pInstance->Initialize(pArg)))
	{
		MSG_BOX("Failed to Clone : CLevelTrigger");
		pInstance.reset();
	}
	return pInstance;
}
