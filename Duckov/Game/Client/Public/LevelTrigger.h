#pragma once
#include "Client_Defines.h"
#include "ContainerObject.h"
NS_BEGIN(Client)
class CLevelTrigger : public CContainerObject
{
public:
	typedef struct tagLevelTriggerDesc : public CContainerObject::CONTAINEROBJECT_DESC
	{
		LEVEL		eNextLevel = { LEVEL::END };
		float3_t	vNextPlayerPos = {};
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
	shared_ptr<CCube_Collider>		m_pCube_Collider = { nullptr };
	LEVEL							m_eNextLevelID = { LEVEL::END };
	float3_t						m_vNextPlayer_Pos = {};
private:
	HRESULT		Ready_Components();
	HRESULT		Ready_PartObjects();
public:
	static shared_ptr<CLevelTrigger>Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
	shared_ptr<CPrototype> Clone(void* pArg) override;
};

NS_END