#pragma once
#include "Enemy.h"

NS_BEGIN(Client)
class CLittle_Duck : public CEnemy
{
public:
	typedef struct tagLittleDuck_Desc : public CEnemy::ENEMY_DESC
	{
		const wchar_t* pHelmetTag = { nullptr };
		const wchar_t* pArmorTag = { nullptr };
		const wchar_t* pWeaponTag = { nullptr };
		const wchar_t* pName = { nullptr };
		const char_t* pHandBone = { nullptr };
		float3_t vWeaponOffset = {};
		ITEM_TYPE eWeaponType = { ITEM_TYPE::GUN };
	}LITTLEDUCK_DESC;

private:
	CLittle_Duck(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
public:
	~CLittle_Duck() = default;

public:
	virtual HRESULT Initialize_Prototype() override;
	virtual HRESULT Initialize(void* pArg) override;
	virtual	void	Priority_Update(f32_t fDeltaTime) override;
	virtual	void	Update(f32_t fDeltaTime) override;
	virtual	void	Late_Update(f32_t fDeltaTime) override;
	virtual HRESULT	Render() override;

public:
	shared_ptr<class CBody_Player> Get_Body() { return m_pBody_LittleDuck; }
	virtual void	Take_Damage(const DAMAGE_DESC& Desc)override;

private:
	const wchar_t* m_pBodyTag = { nullptr };
	const wchar_t* m_pHelmetTag = { nullptr };
	const wchar_t* m_pArmorTag = { nullptr };
	const wchar_t* m_pWeaponTag = { nullptr };
	const wchar_t* m_pName = { nullptr };

	shared_ptr<class CBody_Player>			m_pBody_LittleDuck;
	shared_ptr<class CWeapon_TargetDummy>	m_pWeapon_LittleDuck;

	f32_t				m_fDetectRange = { 10.f };
	f32_t				m_fLostRange = { 25.f };
	f32_t				m_fAttackRange = { 8.f };
	f32_t				m_fCloseRage = { 3.f };
	f32_t				m_fRollCoolTime = { 0.f };
	f32_t				m_fRollInterval = { 10.f };

	f32_t				m_fOrbitDir = { 1.f };

	float3_t			m_vWeaponOffset = {};
	const char_t*		m_pHandBone = { nullptr };
	ITEM_TYPE			m_eWeaponType = { ITEM_TYPE::GUN };

	bool_t				m_bEncountPlayer = { false };


private:
	virtual HRESULT			Ready_PartObjects(const wchar_t* pName)override;
	virtual	HRESULT			Ready_Components();
	
private:
	void			Update_State(f32_t fDeltaTime);
	void			Initialize_State(MONSTER_STATE eNext);

	void			Update_State_Idle(f32_t fDeltaTime);
	void			Update_State_Move(f32_t fDeltaTime);
	void			Update_State_Roll(f32_t fDeltaTime);
	void			Update_State_Attack(f32_t fDeltaTime);

	void			Update_State_GunAttack(f32_t fDeltaTime);
	void			Update_State_MeleeAttack(f32_t fDeltaTime);

	void			Change_Animation(PLAYER_ANIM eMoveState, bool_t bUpper = false, f32_t fAnimPlaySpeed = 1.f, f32_t fBlendDuration = 0.2f);
	

public:
	static shared_ptr<CLittle_Duck>	Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
	virtual shared_ptr<CPrototype> Clone(void* pArg) override;

};

NS_END