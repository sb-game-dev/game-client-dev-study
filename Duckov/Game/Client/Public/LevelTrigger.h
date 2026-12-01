#pragma once
#include "Client_Defines.h"
#include "GameObject.h"
NS_BEGIN(Client)
class CLevelTrigger : public CGameObject
{
public:
	typedef struct tagLevelTriggerDesc : public CGameObject::GAMEOBJECT_DESC
	{
		LEVEL  eNextLevel;
	}LEVELTRIGGER_DESC;
private:
	CLevelTrigger(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
public:
	~CLevelTrigger() = default;

public:
	virtual HRESULT Initialize_Prototype() override;
	virtual HRESULT Initialize(void* pArg) override;
	virtual	void	Priority_Update(f32_t fDeltaTime) override;
	virtual	void	Update(f32_t fDeltaTime) override;
	virtual	void	Late_Update(f32_t fDeltaTime) override;
	virtual HRESULT	Render() override;

public:
	virtual void	TriggerEnter(shared_ptr<class CCollider> pOtherCollider)override;

private:
	shared_ptr<CCube_Collider>		m_pCubeCollider = { nullptr };
	LEVEL							m_eNextLevelID = { LEVEL::END };
private:
	HRESULT		Ready_Components();
public:
	static shared_ptr<CLevelTrigger>Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
	shared_ptr<CPrototype> Clone(void* pArg) override;
};

NS_END