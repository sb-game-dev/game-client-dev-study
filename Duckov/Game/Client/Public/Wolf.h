#pragma once
#include "Client_Defines.h"
#include "ContainerObject.h"

NS_BEGIN(Client)
class CWolf : public CContainerObject
{
public:
	typedef struct tagWolfDesc : public CONTAINEROBJECT_DESC
	{
		shared_ptr<CNavigation>		pTargetNavigation;
		shared_ptr<CTransform>		pTargetTransform;
		shared_ptr<class CInven>	pInven;
	}WOLF_DESC;
private:
	CWolf(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
public:
	~CWolf() = default;

public:
	virtual HRESULT Initialize_Prototype() override;
	virtual HRESULT Initialize(void* pArg) override;
	virtual	void	Priority_Update(f32_t fDeltaTime) override;
	virtual	void	Update(f32_t fDeltaTime) override;
	virtual	void	Late_Update(f32_t fDeltaTime) override;
	virtual HRESULT	Render() override;
	virtual HRESULT	Render_Occluded() override;

public:
	virtual void	TriggerEnter(shared_ptr<class CCollider> pOtherCollider)override;
	virtual void	Take_Damage(const DAMAGE_DESC& Desc)override;

protected:
	shared_ptr<CCube_Collider>		m_pCube_Collider = { nullptr };
	shared_ptr<CModel>				m_pModelCom = { nullptr };
	shared_ptr<CVertexShader>		m_pVSCom = { nullptr };
	shared_ptr<CPixelShader>		m_pPSCom = { nullptr };
	shared_ptr<CPixelShader>		m_pPS_Occluded = { nullptr };
	shared_ptr<CNavigation>			m_pNavigationCom = { nullptr };

	weak_ptr<class CInven>			m_pInven;

protected:
	weak_ptr<CNavigation>			m_pTargetNavigation;
	weak_ptr<CTransform>			m_pTargetTransform;
	shared_ptr<class CUI_HpBar>		m_pHpBar = { nullptr };

protected:
	f32_t							m_fHitTimeRemaining = { 0.f };
	f32_t							m_fHitDuration = { 0.15f };		
	shared_ptr<CConstantBuffer>		m_pCBHitRatio = { nullptr };
	float4_t						m_vHitRatio = {};

protected:
	vector<weak_ptr<CGameObject>>	m_Hit_Targets;
	DAMAGE_DESC						m_tDamageDesc = {};
	
	enum class Monster_State { IDLE, RUN, ATTACK, END };
	Monster_State					m_eMonster_State = { Monster_State::IDLE };
	Monster_State					m_ePreMonster_State = { Monster_State::IDLE };

private:
	HRESULT			Ready_Components();
	HRESULT			Ready_PartObjects();
	HRESULT			Ready_ConstantBuffer();
	void			Update_ConstantBuffer(fmatrix_t matWorld);

	HRESULT			Bind_Shader(shared_ptr<CPixelShader> pPS);
	HRESULT			Bind_ShaderResources(const matrix_t& matWorld);

	HRESULT			Render_Mesh(const XMMATRIX& matWorld, shared_ptr<CPixelShader> pPS = nullptr);
	void			Create_DeadBox();
public:
	static shared_ptr<CWolf> Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
	virtual shared_ptr<CPrototype> Clone(void* pArg) override;
};

NS_END