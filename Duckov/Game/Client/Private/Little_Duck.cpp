#include "Little_Duck.h"
#include "Body_Player.h"
#include "Helmet_TargetDummy.h"
#include "Armor_TargetDummy.h"
#include "Weapon_TargetDummy.h"
#include "UI_DialogueBubble.h"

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
		m_pName = pDesc->pName;
		m_vWeaponOffset = pDesc->vWeaponOffset;
		m_pHandBone = pDesc->pHandBone;
		m_eWeaponType = pDesc->eWeaponType;
	}

	if (FAILED(Ready_PartObjects(m_pName)))
		return E_FAIL;
	if (FAILED(Ready_Components()))
		return E_FAIL;

	return S_OK;
}

void CLittle_Duck::Priority_Update(f32_t fDeltaTime)
{

	__super::Priority_Update(fDeltaTime);
}

void CLittle_Duck::Update(f32_t fDeltaTime)
{
	Update_State(fDeltaTime);
	m_fRollCoolTime = max(m_fRollCoolTime - fDeltaTime, 0.f);

	__super::Update(fDeltaTime);

	m_pCube_Collider->Update_Info();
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

void CLittle_Duck::Take_Damage(const DAMAGE_DESC& Desc)
{
	__super::Take_Damage(Desc);

	if (m_fRollCoolTime <= 0)
		Initialize_State(MONSTER_STATE::ROLL);
}

HRESULT CLittle_Duck::Ready_PartObjects(const wchar_t* pName)
{
	if (FAILED(__super::Ready_PartObjects(pName)))
		return E_FAIL;

	if (nullptr != m_pBodyTag)
	{
		CBody_Player::BODY_DESC     BodyDesc{};
		BodyDesc.pParentTransformCom = m_pTransformCom;
		BodyDesc.pGroundPlane = &m_vGroundPlane;
		BodyDesc.pModelTag = m_pBodyTag;
		BodyDesc.eBodyLevel = LEVEL(m_iLevelIndex);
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
		//ArmorDesc.vModelScale = float3_t{ 1.2f,1.2f,1.2f };
		if (FAILED(__super::Add_PartObject(ETOUI(m_iLevelIndex), Proto::Obj_Armor_TargetDummy,
			TEXT("Part_Armor"), &ArmorDesc)))
			return E_FAIL;
	}
	if (nullptr != m_pWeaponTag && nullptr != m_pHandBone)
	{
		CWeapon_TargetDummy::Weapon_TargetDummy_DESC        WeaponDesc{};
		WeaponDesc.pParentTransformCom = m_pTransformCom;
		WeaponDesc.pSocketMatrix = m_pBody_LittleDuck->Get_SocketMatrix(m_pHandBone);
		WeaponDesc.pWeaponTag = m_pWeaponTag;
		WeaponDesc.eWeaponType = m_eWeaponType;
		WeaponDesc.vWeaponOffset = m_vWeaponOffset;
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
	m_pCube_Collider->Set_Offset({ 0.f, AABB.Extents.y, 0.f });
	m_pCube_Collider->Set_IsTrigger(false);
	return S_OK;
}

void CLittle_Duck::Update_State(f32_t fDeltaTime)
{
	switch (m_eMonster_State)
	{
	case MONSTER_STATE::IDLE:           Update_State_Idle(fDeltaTime);          break;
	case MONSTER_STATE::MOVE:           Update_State_Move(fDeltaTime);          break;
	case MONSTER_STATE::ATTACK:         Update_State_Attack(fDeltaTime);        break;
	case MONSTER_STATE::ROLL:           Update_State_Roll(fDeltaTime);          break;
	}
}

void CLittle_Duck::Initialize_State(MONSTER_STATE eNext)
{
	m_eMonster_State = eNext;
	switch (m_eMonster_State)
	{
	case MONSTER_STATE::IDLE:
		m_pWeapon_LittleDuck->Set_Fire(false);
		break;
	case MONSTER_STATE::MOVE:
		m_pTransformCom->Set_Speed(2.5f);
		m_pWeapon_LittleDuck->Set_Fire(false);
		if (false == m_bEncountPlayer)
		{
			m_pDialogueBubble->Set_DialogeBubbleType(CUI_DialogueBubble::BUBBLE_TYPE::QUESTION);
		}
		break;
	case MONSTER_STATE::ATTACK:
		m_pTransformCom->Set_Speed(2.5f);
		if (false == m_bEncountPlayer)
		{
			m_bEncountPlayer = true;
			m_pDialogueBubble->Set_DialogeBubbleType(CUI_DialogueBubble::BUBBLE_TYPE::EXCLAMATION);
		}
		m_fOrbitDir = (0 == rand() % 2 ? 1.f : -1.f);
		if(m_eWeaponType == ITEM_TYPE::GUN) m_pWeapon_LittleDuck->Set_Fire(true);
		break;
	case MONSTER_STATE::ROLL:
		m_pTransformCom->Set_Speed(5.0f);

		m_pWeapon_LittleDuck->Set_Fire(false);
		m_fRollCoolTime = m_fRollInterval;

		vector_t vPos = m_pTransformCom->Get_State(STATE::POSITION);
		vector_t vRight = m_pTransformCom->Get_State(STATE::RIGHT);
		vPos += (0 == rand() % 2 ? 1.f : -1.f) *vRight * 0.3f;
		m_pCube_Collider->Set_Active(false);
		m_pTransformCom->LookAt(vPos);
		break;
	}
}

void CLittle_Duck::Update_State_Idle(f32_t fDeltaTime)
{
	auto pTargetTransform = m_pTargetTransform.lock();
	if (nullptr == pTargetTransform)
		return;
	vector_t vPos = m_pTransformCom->Get_State(STATE::POSITION);
	vector_t vPlayerPos = pTargetTransform->Get_State(STATE::POSITION);

	if (XMVectorGetX(XMVector3LengthSq(vPlayerPos - vPos)) <= m_fDetectRange * m_fDetectRange)
	{
		Initialize_State(MONSTER_STATE::MOVE);
		return;
	}

	Change_Animation(PLAYER_ANIM::IDLE);
}

void CLittle_Duck::Update_State_Move(f32_t fDeltaTime)
{
	auto pTargetNavigation = m_pTargetNavigation.lock();
	auto pTargetTransform = m_pTargetTransform.lock();
	if (nullptr == pTargetNavigation || nullptr == pTargetTransform)
		return;

	vector_t vPos = m_pTransformCom->Get_State(STATE::POSITION);
	vector_t vPlayerPos = pTargetTransform->Get_State(STATE::POSITION);
	int32_t iCellIndex = m_pNavigationCom->Get_CurrentCellIndex();
	int32_t iPlayerCellIndex = pTargetNavigation->Get_CurrentCellIndex();
	f32_t	fDistanceSq = XMVectorGetX(XMVector3LengthSq(vPlayerPos - vPos));

	// 플레이어와 거리가 멀어졌을 때 -> Idle
	if (fDistanceSq >= m_fLostRange * m_fLostRange)
	{
		Initialize_State(MONSTER_STATE::IDLE);	
		return;
	}
	// 플레이어가 사정거리 안에 있을 때 && 벽이 없을 때 -> 공격
	else if (fDistanceSq <= m_fAttackRange * m_fAttackRange && 
		m_pNavigationCom->Raycast(vPos, vPlayerPos, iCellIndex, iPlayerCellIndex))
	{
		Initialize_State(MONSTER_STATE::ATTACK);	
		return;
	}
	else
	{
		m_pTransformCom->Follow_Route(pTargetNavigation->Get_CurrentCellIndex(), vPlayerPos, fDeltaTime, m_pNavigationCom);
	}

	Change_Animation(PLAYER_ANIM::WALK_FORWARD_RH);
}

void CLittle_Duck::Update_State_Roll(f32_t fDeltaTime)
{
	if (m_pBody_LittleDuck->Is_Animation_Finished())
	{
		Initialize_State(MONSTER_STATE::MOVE);
		m_pCube_Collider->Set_Active(true);
		return;
	}

	m_pTransformCom->Go_Straight(fDeltaTime, m_pNavigationCom);
	Change_Animation(PLAYER_ANIM::ROLL);
}

void CLittle_Duck::Update_State_Attack(f32_t fDeltaTime)
{
	if (m_eWeaponType == ITEM_TYPE::GUN)		
		Update_State_GunAttack(fDeltaTime);
	else
		Update_State_MeleeAttack(fDeltaTime);	
}

void CLittle_Duck::Update_State_GunAttack(f32_t fDeltaTime)
{
	auto pTargetNavigation = m_pTargetNavigation.lock();
	auto pTargetTransform = m_pTargetTransform.lock();
	if (nullptr == pTargetNavigation || nullptr == pTargetTransform)
		return;

	vector_t vPos = m_pTransformCom->Get_State(STATE::POSITION);
	vector_t vRight = m_pTransformCom->Get_State(STATE::RIGHT);
	vector_t vPlayerPos = pTargetTransform->Get_State(STATE::POSITION);

	int32_t iCellIndex = m_pNavigationCom->Get_CurrentCellIndex();
	int32_t iPlayerCellIndex = pTargetNavigation->Get_CurrentCellIndex();
	if (false == m_pNavigationCom->Raycast(vPos, vPlayerPos, iCellIndex, iPlayerCellIndex))
	{
		Initialize_State(MONSTER_STATE::MOVE);	return;
	}

	if (false == m_pTransformCom->Rotate_Around(vPlayerPos, m_fOrbitDir, fDeltaTime, m_pNavigationCom))
	{
		m_fOrbitDir *= -1.f;
		if (false == m_pTransformCom->Rotate_Around(vPlayerPos, m_fOrbitDir, fDeltaTime, m_pNavigationCom))
		{
			Initialize_State(MONSTER_STATE::MOVE);	return;
		}
	}

	f32_t	fDistance = XMVectorGetX(XMVector3Length(vPlayerPos - vPos));
	m_pTransformCom->LookAt(XMVectorSetY(vPlayerPos, XMVectorGetY(vPos)));

	if (fDistance > m_fCloseRage)
	{
		m_pTransformCom->Follow_Route(pTargetNavigation->Get_CurrentCellIndex(), vPlayerPos, fDeltaTime, m_pNavigationCom);
		Change_Animation(PLAYER_ANIM::WALK_LEFT_RH_OUT);
	}
}

void CLittle_Duck::Update_State_MeleeAttack(f32_t fDeltaTime)
{
	auto pTargetNavigation = m_pTargetNavigation.lock();
	auto pTargetTransform = m_pTargetTransform.lock();
	if (nullptr == pTargetNavigation || nullptr == pTargetTransform)
		return;

	vector_t vPos = m_pTransformCom->Get_State(STATE::POSITION);
	vector_t vRight = m_pTransformCom->Get_State(STATE::RIGHT);
	vector_t vPlayerPos = pTargetTransform->Get_State(STATE::POSITION);


	int32_t iCellIndex = m_pNavigationCom->Get_CurrentCellIndex();
	int32_t iPlayerCellIndex = pTargetNavigation->Get_CurrentCellIndex();
	if (false == m_pNavigationCom->Raycast(vPos, vPlayerPos, iCellIndex, iPlayerCellIndex))
	{
		Initialize_State(MONSTER_STATE::MOVE);	return;
	}

	m_pTransformCom->LookAt(XMVectorSetY(vPlayerPos, XMVectorGetY(vPos)));
	f32_t	fDistance = XMVectorGetX(XMVector3Length(vPlayerPos - vPos));
	if (fDistance > 1.f)
	{
		Change_Animation(PLAYER_ANIM::WALK_FORWARD_RH);
		m_pTransformCom->Follow_Route(pTargetNavigation->Get_CurrentCellIndex(), vPlayerPos, fDeltaTime, m_pNavigationCom);
	}
	else
	{
		Change_Animation(PLAYER_ANIM::ATTACK_L2R);
		if (m_pBody_LittleDuck->Is_Animation_Finished())
			Change_Animation(PLAYER_ANIM::WALK_FORWARD_RH);
	}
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
