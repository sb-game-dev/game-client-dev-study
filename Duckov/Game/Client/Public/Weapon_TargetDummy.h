#pragma once

#include "Client_Defines.h"
#include "PartObject.h"

NS_BEGIN(Client)

class CWeapon_TargetDummy final : public CPartObject
{
public:
	typedef struct tagWeapon_TargetDummyDesc : public CPartObject::PARTOBJECT_DESC
	{
		const float4x4_t* pSocketMatrix = { nullptr };
		const wchar_t* pWeaponTag = { nullptr };
		ITEM_TYPE		eWeaponType = {};
		float3_t		vWeaponOffset = {};
	}Weapon_TargetDummy_DESC;
private:
	CWeapon_TargetDummy(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
public:
	virtual ~CWeapon_TargetDummy() = default;

public:
	virtual HRESULT Initialize_Prototype() override;
	virtual HRESULT Initialize(void* pArg) override;
	virtual void Priority_Update(f32_t fDeltaTime) override;
	virtual void Update(f32_t fDeltaTime) override;
	virtual void Late_Update(f32_t fDeltaTime) override;
	virtual HRESULT Render() override;

	HRESULT	Change_Model(const wstring_t& strModelPath);
	void	Play_FireAnim(const f32_t fDeltaTime);

	void	Update_MeleeAttack();
	void	Set_ColliderActive(bool_t bActive) { m_bActive = bActive; }
	void	TriggerEnter(shared_ptr<class CCollider> pOtherCollider) override;
	void	Clear_Hit_Targets();
	void	Set_Fire(bool_t bFire) { m_bFire = bFire; }
	void	Set_FireInterval(f32_t fFireinterval) { m_fFireinterval = fFireinterval; }

private:
	shared_ptr<CVertexShader>				m_pVSCom = { nullptr };
	shared_ptr<CPixelShader>				m_pPSCom = { nullptr };
	shared_ptr<CModel>						m_pModelCom = { nullptr };
	shared_ptr<CCube_Collider>				m_pCube_Collider = { nullptr };

	weak_ptr<class CBullet_Manager>			m_pBullet_Manager;
	const wchar_t* m_pModelTag;

private:
	const float4x4_t*	m_pSocketMatrix = { nullptr };
	float3_t			m_vWeaponOffset = {};

private:
	f32_t		m_fFireTimer = { 0.f };
	f32_t		m_fFireinterval = { 0.5f };
	uint32_t	m_iFireCnt = {};
	bool_t		m_bFire = { false };
	ITEM_TYPE	m_eWeaponType = {ITEM_TYPE::GUN};

private:
	uint32_t			m_iCurAmmo = { 15 };
	uint32_t			m_iMaxAmmo = { 15 };

	bool_t				m_isReloading = { false };
	f32_t				m_fReloadTime = { 2.f };
	f32_t				m_fReloadTimer = { 0.f };

private:
	f32_t m_fRecoilOffset = { 0.f };

	f32_t m_fAimBlend = { 1.f };
	f32_t m_fAimBlendDuration = { 0.2f };

private:
	vector<weak_ptr<CGameObject>>		m_Hit_Targets;
	DAMAGE_DESC							m_tDamageDesc = {};

private:
	HRESULT Ready_Components();
	HRESULT Bind_Shader();
	HRESULT Bind_ShaderResources(const matrix_t& matWorld);

private:
	void	Update_GunAttack(f32_t fDeltaTime);
	void	Fire(const float3_t vPos, const float3_t& vDir, f32_t fSpeed);
	void	Update_Reload(f32_t fDeltaTime);

public:
	static shared_ptr<CWeapon_TargetDummy> Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
	virtual shared_ptr<CPrototype> Clone(void* pArg) override;
};

NS_END