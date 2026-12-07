#pragma once
#include "Client_Defines.h"
#include "ContainerObject.h"

NS_BEGIN(Client)
class CEnemy : public CContainerObject
{
public:
	typedef struct tagEnemyDesc : public CONTAINEROBJECT_DESC
	{
		shared_ptr<CNavigation>		pTargetNavigation;
		shared_ptr<CTransform>		pTargetTransform;
	}ENEMY_DESC;
protected:
	CEnemy(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
public:
	~CEnemy() = default;

public:
	virtual HRESULT Initialize_Prototype() override;
	virtual HRESULT Initialize(void* pArg) override;
	virtual	void	Priority_Update(f32_t fDeltaTime) override;
	virtual	void	Update(f32_t fDeltaTime) override;
	virtual	void	Late_Update(f32_t fDeltaTime) override;
	virtual HRESULT	Render() override;

public:
	virtual void	TriggerEnter(shared_ptr<class CCollider> pOtherCollider)override;
	virtual void	Take_Damage(const DAMAGE_DESC& Desc)override;

protected:
	shared_ptr<CCube_Collider>		m_pCube_Collider = { nullptr };
	shared_ptr<CNavigation>			m_pNavigationCom = { nullptr };

protected:
	weak_ptr<CNavigation>			m_pTargetNavigation;
	weak_ptr<CTransform>			m_pTargetTransform;
	shared_ptr<class CUI_HpBar>		m_pHpBar = { nullptr };

protected:
	vector<weak_ptr<CGameObject>>	m_Hit_Targets;
	DAMAGE_DESC						m_tDamageDesc = {};

protected:
	float4_t m_vGroundPlane = { 0.f, 1.f, 0.f, 0.f };

protected:
	enum class Monster_State { IDLE, RUN, ATTACK, END };
	Monster_State					m_eMonster_State = { Monster_State::IDLE };
	Monster_State					m_ePreMonster_State = { Monster_State::IDLE };

protected:
	virtual HRESULT			Ready_PartObjects();

public:
	virtual shared_ptr<CPrototype> Clone(void* pArg) override;
};

NS_END