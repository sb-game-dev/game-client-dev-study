#pragma once
#include "Client_Defines.h"
#include "GameObject.h"
NS_BEGIN(Client)
class CBase_Terrain1 : public CGameObject
{
private:
	CBase_Terrain1(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
public:
	~CBase_Terrain1() = default;

public:
	virtual HRESULT		Initialize_Prototype() override;
	virtual HRESULT		Initialize(void* pArg) override;
	virtual	void		Priority_Update(f32_t fDeltaTime) override;
	virtual	void		Update(f32_t fDeltaTime) override;
	virtual	void		Late_Update(f32_t fDeltaTime) override;
	virtual HRESULT		Render() override;
	virtual bool_t		Raycast(fvector_t vRayOrigin, fvector_t vRayDir, float3_t& vOutHitPos, f32_t& fOutDist) override;

#ifdef _DEBUG
	void				Add_Cell(float3_t* vPoints) { m_pNavigationCom->Add_Cell(vPoints); }
#endif

private:
	shared_ptr<CModel>				m_pModelCom = { nullptr };
	shared_ptr<CVertexShader>		m_pVSCom = { nullptr };
	shared_ptr<CPixelShader>		m_pPSCom = { nullptr };
	shared_ptr<CNavigation>			m_pNavigationCom = { nullptr };
	
private:
	HRESULT Ready_Components();
	HRESULT	Ready_ConstantBuffer();

	HRESULT Bind_Shader();
	HRESULT Bind_ShaderResources();

public:
	static shared_ptr<CBase_Terrain1> Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
	shared_ptr<CPrototype> Clone(void* pArg) override;
};

NS_END