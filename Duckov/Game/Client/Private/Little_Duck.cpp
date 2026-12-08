#include "Little_Duck.h"
#include "Body_Player.h"
#include "Helmet_TargetDummy.h"
#include "Armor_TargetDummy.h"
#include "Weapon_TargetDummy.h"

CLittle_Duck::CLittle_Duck(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
	:CEnemy{ pDevice, pContext }
{
}

HRESULT CLittle_Duck::Initialize_Prototype()
{
	if (FAILED(__super::Initialize_Prototype()))
		return E_FAIL;
	return S_OK;
}

HRESULT CLittle_Duck::Initialize(void* pArg)
{
	if (FAILED(__super::Initialize(pArg)))
		return E_FAIL;
	if (nullptr != pArg)
	{
		auto pDesc = static_cast<LITTLEDUCK_DESC*>(pArg);
		m_pBodyTag = pDesc->pBodyTag;
		m_pArmorTag = pDesc->pArmorTag;
		m_pHelmetTag = pDesc->pHelmetTag;
		m_pWeaponTag = pDesc->pWeaponTag;
	}

	if (FAILED(Ready_PartObjects()))
		return E_FAIL;
	if (FAILED(Ready_Components()))
		return E_FAIL;

	return S_OK;
}

void CLittle_Duck::Priority_Update(f32_t fDeltaTime)
{
	__super::Priority_Update(fDeltaTime);

	Update_State(fDeltaTime);
}

void CLittle_Duck::Update(f32_t fDeltaTime)
{
	__super::Update(fDeltaTime);
}

void CLittle_Duck::Late_Update(f32_t fDeltaTime)
{
	__super::Late_Update(fDeltaTime);
}

HRESULT CLittle_Duck::Render()
{
	if (FAILED(__super::Render()))
		return E_FAIL;

	return S_OK;
}

HRESULT CLittle_Duck::Ready_PartObjects()
{
	if (FAILED(__super::Ready_PartObjects()))
		return E_FAIL;

	if (nullptr != m_pBodyTag)
	{
		CBody_Player::BODY_DESC     BodyDesc{};
		BodyDesc.pParentTransformCom = m_pTransformCom;
		BodyDesc.pGroundPlane = &m_vGroundPlane;
		BodyDesc.pModelTag = m_pBodyTag;
		if (FAILED(__super::Add_PartObject(ETOUI(LEVEL::STATIC), Proto::Obj_Body_Player,
			TEXT("Part_Body"), &BodyDesc)))
			return E_FAIL;
		m_pBody_LittleDuck = dynamic_pointer_cast<CBody_Player>(m_PartObjects[TEXT("Part_Body")]);
	}
	if (nullptr != m_pHelmetTag)
	{
		CHelmet_TargetDummy::HELMETTARGETDUMMY_DESC        HelmetDesc{};
		HelmetDesc.pParentTransformCom = m_pTransformCom;
		HelmetDesc.pSocketMatrix = m_pBody_LittleDuck->Get_SocketMatrix("Head");
		HelmetDesc.pHelmetTag = m_pHelmetTag;
		if (FAILED(__super::Add_PartObject(ETOUI(m_iLevelIndex), Proto::Obj_Helmet_TargetDummy,
			TEXT("Part_Helmet"), &HelmetDesc)))
			return E_FAIL;
	}
	if (nullptr != m_pArmorTag)
	{
		CArmor_TargetDummy::ARMORTARGETDUMMY_DESC        ArmorDesc{};
		ArmorDesc.pParentTransformCom = m_pTransformCom;
		ArmorDesc.pSocketMatrix = m_pBody_LittleDuck->Get_SocketMatrix("Spine.001");
		ArmorDesc.pArmorTag = m_pArmorTag;
		if (FAILED(__super::Add_PartObject(ETOUI(m_iLevelIndex), Proto::Obj_Armor_TargetDummy,
			TEXT("Part_Armor"), &ArmorDesc)))
			return E_FAIL;
	}
	if (nullptr != m_pWeaponTag)
	{
		CWeapon_TargetDummy::Weapon_TargetDummy_DESC        WeaponDesc{};
		WeaponDesc.pParentTransformCom = m_pTransformCom;
		WeaponDesc.pSocketMatrix = m_pBody_LittleDuck->Get_SocketMatrix("Hand.R");
		WeaponDesc.pWeaponTag = m_pWeaponTag;
		if (FAILED(__super::Add_PartObject(ETOUI(m_iLevelIndex), Proto::Obj_Weapon_TargetDummy,
			TEXT("Part_Weapon"), &WeaponDesc)))
			return E_FAIL;
		m_pWeapon_LittleDuck = dynamic_pointer_cast<CWeapon_TargetDummy>(m_PartObjects[TEXT("Part_Weapon")]);
	}
	return S_OK;
}

HRESULT CLittle_Duck::Ready_Components()
{
	if (m_iLevelIndex == ETOUI(LEVEL::BASE))
	{
		if (FAILED(__super::Add_Component(m_iLevelIndex, Proto::Base1_Navigation, TEXT("Com_Navigation"), m_pNavigationCom)))
			return E_FAIL;
	}
	else if (m_iLevelIndex == ETOUI(LEVEL::ZEROZONE))
	{
		if (FAILED(__super::Add_Component(m_iLevelIndex, Proto::ZeroZone_Navigation, TEXT("Com_Navigation"), m_pNavigationCom)))
			return E_FAIL;
	}
	if (FAILED(__super::Add_Component(ETOUI(LEVEL::STATIC), Proto::Cube_Collider, TEXT("Com_Cube_Collider"), m_pCube_Collider)))
		return E_FAIL;

	const BoundingBox& AABB = m_pBody_LittleDuck->Get_AABB();
	m_pCube_Collider->Set_OBBSize(AABB);
	m_pCube_Collider->Set_Offset({ 0.f, AABB.Center.y, 0.f });
	m_pCube_Collider->Set_IsTrigger(false);
	return S_OK;
}



void CLittle_Duck::Update_State(f32_t fDeltaTime)
{
	switch (m_eState)
	{
	case LITTLEDUCK_STATE::IDLE:           Update_State_Idle(fDeltaTime);          break;
	case LITTLEDUCK_STATE::WALK:           Update_State_Walk(fDeltaTime);          break;
	case LITTLEDUCK_STATE::ROLL:           Update_State_Roll(fDeltaTime);          break;
	case LITTLEDUCK_STATE::ATTACK:         Update_State_Attack(fDeltaTime);        break;
	}
}

void CLittle_Duck::Initialize_State(LITTLEDUCK_STATE eNext)
{
	m_eState = eNext;
	switch (m_eState)
	{
	case LITTLEDUCK_STATE::IDLE:                break;
	case LITTLEDUCK_STATE::WALK:                break;
	case LITTLEDUCK_STATE::ROLL:                break;
	case LITTLEDUCK_STATE::ATTACK:				break;
	}
}

void CLittle_Duck::Update_State_Idle(f32_t fDeltaTime)
{
	auto pTargetTransform = m_pTargetTransform.lock();
	if (nullptr == pTargetTransform)
		return;
	vector_t vPos = m_pTransformCom->Get_State(STATE::POSITION);
	vector_t vPlayerPos = pTargetTransform->Get_State(STATE::POSITION);

	if (XMVectorGetX(XMVector3LengthSq(vPlayerPos - vPos)) <= 5.f * 5.f)
	{
		Initialize_State(LITTLEDUCK_STATE::WALK); 
		return;
	}

	Change_Animation(PLAYER_ANIM::IDLE);
}

void CLittle_Duck::Update_State_Walk(f32_t fDeltaTime)
{
	auto pTargetNavigation = m_pTargetNavigation.lock();
	auto pTargetTransform = m_pTargetTransform.lock();
	if (nullptr == pTargetNavigation || nullptr == pTargetTransform)
		return;

	vector_t vPos = m_pTransformCom->Get_State(STATE::POSITION);
	vector_t vPlayerPos = pTargetTransform->Get_State(STATE::POSITION);

	// 플레이어와 거리가 멀어졌을 때 -> Idle
	if (XMVectorGetX(XMVector3LengthSq(vPlayerPos - vPos)) >= 10.f * 10.f)
	{
		m_pWeapon_LittleDuck->Set_Fire(false);
		Initialize_State(LITTLEDUCK_STATE::IDLE); 
		return;
	}
	// 플레이어가 사정거리 안에 있을 때 -> 공격
	else
	{
		m_pWeapon_LittleDuck->Set_Fire(true);
		m_pTransformCom->Follow_Route(pTargetNavigation->Get_CurrentCellIndex(), vPlayerPos, fDeltaTime, m_pNavigationCom);
	}

	Change_Animation(PLAYER_ANIM::WALK_FORWARD_RH);
}

void CLittle_Duck::Update_State_Roll(f32_t fDeltaTime)
{

}

void CLittle_Duck::Update_State_Attack(f32_t fDeltaTime)
{

}

void CLittle_Duck::Change_Animation(PLAYER_ANIM eMoveState, bool_t bUpper, f32_t fAnimPlaySpeed, f32_t fBlendDuration)
{
	m_pBody_LittleDuck->Change_Animation(eMoveState, bUpper, fAnimPlaySpeed, fBlendDuration);
}

shared_ptr<CLittle_Duck> CLittle_Duck::Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
{
	auto pInstance = shared_ptr<CLittle_Duck>(new CLittle_Duck(pDevice, pContext));

	if (FAILED(pInstance->Initialize_Prototype()))
	{
		MSG_BOX("Create Failed : CLittle_Duck");
		pInstance.reset();
	}
	return pInstance;
}

shared_ptr<CPrototype> CLittle_Duck::Clone(void* pArg)
{
	auto pInstance = shared_ptr<CLittle_Duck>(new CLittle_Duck(*this));

	if (FAILED(pInstance->Initialize(pArg)))
	{
		MSG_BOX("Clone Failed : CLittle_Duck");
		pInstance.reset();
	}
	return pInstance;
}
