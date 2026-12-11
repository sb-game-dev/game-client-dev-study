#pragma once
#include "Client_Defines.h"
#include "GameObject.h"

NS_BEGIN(Client)
class CSandBag : public CGameObject
{
public:
	typedef struct tagWolfDesc : public GAMEOBJECT_DESC
	{

	}SANDBAG_DESC;
private:
	CSandBag(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
public:
	~CSandBag() = default;

public:
	virtual HRESULT Initialize_Prototype() override;
	virtual HRESULT Initialize(void* pArg) override;
	virtual	void	Priority_Update(f32_t fDeltaTime) override;
	virtual	void	Update(f32_t fDeltaTime) override;
	virtual	void	Late_Update(f32_t fDeltaTime) override;
	virtual HRESULT	Render() override;

public:
	virtual void	CollisionEnter(shared_ptr<class CCollider> pOtherCollider)override;
	virtual void	Take_Damage(const DAMAGE_DESC& Desc)override;

	bool_t			Get_Touched() { return m_bTouched; }

private:
	shared_ptr<CCube_Collider>		m_pCube_Collider = { nullptr };
	shared_ptr<CModel>				m_pModelCom = { nullptr };
	shared_ptr<CVertexShader>		m_pVSCom = { nullptr };
	shared_ptr<CVertexShader>		m_pVSTouchedCom = { nullptr };
	shared_ptr<CPixelShader>		m_pPSCom = { nullptr };
	shared_ptr<CPixelShader>		m_pPSTouchedCom = { nullptr };

	shared_ptr<CNavigation>			m_pNavigationCom = { nullptr };

private:
	bool_t			m_bBreak = { false };
	bool_t			m_bTouched = { false };
	bool_t			m_bCheckActiveNavCell = { false };
	vector<int32_t>	m_DeactiveCellIndices;

private:
	HRESULT			Ready_Components();
	HRESULT			Ready_ConstantBuffer();
	void			Update_ConstantBuffer();

	HRESULT			Bind_Shader(shared_ptr<CVertexShader> pVS, shared_ptr<CPixelShader> pPS);
	HRESULT			Bind_ShaderResources(const matrix_t& matWorld);

	HRESULT			Render_Mesh(const XMMATRIX& matWorld, shared_ptr<CVertexShader> pVS = nullptr, shared_ptr<CPixelShader> pPS = nullptr);

public:
	static shared_ptr<CSandBag> Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
	virtual shared_ptr<CPrototype> Clone(void* pArg) override;
};

NS_END