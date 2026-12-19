#pragma once
#include "Client_Defines.h"
#include "ContainerObject.h"
#include "DeadBox.h"
#include "UI_DialogueBubble.h"

NS_BEGIN(Client)
class CEnemy : public CContainerObject
{
public:
	typedef struct tagEnemyDesc : public CONTAINEROBJECT_DESC
	{
		shared_ptr<CNavigation>		pTargetNavigation;
		shared_ptr<CTransform>		pTargetTransform;
		shared_ptr<class CInven>	pInven;
		CDeadBox::DEADBOX_TYPE		eDeadBox_Type = { CDeadBox::DEADBOX_TYPE::BBQ };

		const wchar_t* pBodyTag = { nullptr };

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

	void			Make_DeadBoxItem(vector<shared_ptr<ITEM>>& LootItems);
	void			Set_DialogeBubbleType(CUI_DialogueBubble::BUBBLE_TYPE eType);
protected:
	shared_ptr<CCube_Collider>		m_pCube_Collider = { nullptr };
	shared_ptr<CNavigation>			m_pNavigationCom = { nullptr };

protected:
	weak_ptr<CNavigation>			m_pTargetNavigation;
	weak_ptr<CTransform>			m_pTargetTransform;
	weak_ptr<class CInven>			m_pInven;
	shared_ptr<class CUI_HpBar>		m_pHpBar = { nullptr };
	CDeadBox::DEADBOX_TYPE			m_eDeadBox_Type = { CDeadBox::DEADBOX_TYPE::BBQ };

protected:
	vector<weak_ptr<CGameObject>>	m_Hit_Targets;
	DAMAGE_DESC						m_tDamageDesc = {};

protected:
	shared_ptr<class CUI_DialogueBubble>		m_pDialogueBubble = { nullptr };

protected:
	float4_t m_vGroundPlane = { 0.f, 1.f, 0.f, 0.f };

protected:
	enum class MONSTER_STATE { IDLE, MOVE, ATTACK, ROLL, DEAD, END };
	MONSTER_STATE					m_eMonster_State = { MONSTER_STATE::IDLE };
	MONSTER_STATE					m_ePreMonster_State = { MONSTER_STATE::IDLE };

protected:
	virtual HRESULT			Ready_PartObjects(const wchar_t* pName);

private:
	const wchar_t*			m_pBodyTag = {};

private:
	void					Create_DeadBox();

public:
	virtual shared_ptr<CPrototype> Clone(void* pArg) override;
};

NS_END