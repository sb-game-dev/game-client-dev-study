#include "LevelTrigger.h"
#include "Level_Loading.h"
#include "Player.h"
#include "InteractBigCircle.h"
#include "InteractSmallCircle.h"
#include "SelectOption.h"
#include "Inven.h"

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
		m_strOptionName = Desc->strOptionName;
	}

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
	auto pSelectOption = m_pSelecOption.lock();
	if (nullptr != pSelectOption && pSelectOption->Get_ConfirmedIndex() == 0)
	{
		CLevel_Loading::LEVELLOADING_DESC pDesc = {};
		pDesc.vPlayerStartPos = m_vNextPlayer_Pos;
		CGameInstance::Get().ReserveChangeLevel(ETOUI(LEVEL::LOADING), CLevel_Loading::Create(m_pDevice, m_pContext, m_eNextLevelID, &pDesc));
	}
}

HRESULT CLevelTrigger::Render()
{
	return S_OK;
}

HRESULT CLevelTrigger::Ready_Components()
{
	return S_OK;
}

HRESULT CLevelTrigger::Ready_PartObjects()
{
	auto pPlayerTransform = CGameInstance::Get().Find_GameObject(ETOUI(LEVEL::STATIC), TEXT("Layer_Static"), GO::Player)->Get_Transform();
	auto pInven = dynamic_pointer_cast<CInven>(CGameInstance::Get().Find_GameObject(ETOUI(LEVEL::STATIC), TEXT("Layer_Static"), GO::Inven));

	CInteractBigCircle::INTERATCBIGCIRCLE_DESC     BCDesc{};
	BCDesc.pParentTransformCom = m_pTransformCom;
	BCDesc.pPlayerTransform = pPlayerTransform;
	BCDesc.pInven = pInven;

	if (FAILED(__super::Add_PartObject(m_iLevelIndex, Proto::Obj_InteractBigCircle,
		TEXT("Part_BigCircle"), &BCDesc)))
		return E_FAIL;

	CInteractSmallCircle::INTERATCSMALLCIRCLE_DESC     SCDesc{};
	SCDesc.pParentTransformCom = m_pTransformCom;
	SCDesc.pPlayerTransform = pPlayerTransform;
	SCDesc.pInven = pInven;

	if (FAILED(__super::Add_PartObject(m_iLevelIndex, Proto::Obj_InteractSmallCircle,
		TEXT("Part_SmallCircle"), &SCDesc)))
		return E_FAIL;

	vector<wstring_t> Options;
	Options.push_back(m_strOptionName);

	CSelectOption::SELECTOPTION_DESC     SelectOption_Desc{};
	SelectOption_Desc.pParentTransformCom = m_pTransformCom;
	SelectOption_Desc.pPlayerTransform = pPlayerTransform;
	SelectOption_Desc.Options = Options;
	SelectOption_Desc.pInven = pInven;

	if (FAILED(__super::Add_PartObject(m_iLevelIndex, Proto::Obj_SelectOption,
		TEXT("Part_SelectOption"), &SelectOption_Desc)))
		return E_FAIL;
	m_pSelecOption = static_pointer_cast<CSelectOption>(Find_PartObect(TEXT("Part_SelectOption")));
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
