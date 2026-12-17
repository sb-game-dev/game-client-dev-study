#pragma once
#include "Client_Defines.h"
#include "GameObject.h"
NS_BEGIN(Client)
class CRoof_Cutaway : public CGameObject
{
public:
	typedef struct tagRoof_Cutaway_Desc : public CGameObject::GAMEOBJECT_DESC
	{
		wstring_t strModelPath = {};
		f32_t fRoofCutHeight = { 2.77f };
		shared_ptr<CTransform>	pPlayerTransform = { nullptr };
		shared_ptr<CTransform>	pMouseTransform = { nullptr };
	}ROOFCUTAWAY_DESC;
private:
	CRoof_Cutaway(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
public:
	~CRoof_Cutaway() = default;

public:
	virtual HRESULT		Initialize_Prototype() override;
	virtual HRESULT		Initialize(void* pArg) override;
	virtual	void		Priority_Update(f32_t fDeltaTime) override;
	virtual	void		Update(f32_t fDeltaTime) override;
	virtual	void		Late_Update(f32_t fDeltaTime) override;
	virtual HRESULT		Render() override;

private:
	shared_ptr<CModel>				m_pModelCom = { nullptr };
	shared_ptr<CVertexShader>		m_pVSCom = { nullptr };
	shared_ptr<CPixelShader>		m_pPSCom = { nullptr };
	shared_ptr<CConstantBuffer>		m_pCB_RoofCutHeight = { nullptr };
	float4_t						m_vRoofCutHeight = { 2.77f ,2.77f ,2.77f ,2.77f };
	bool_t							m_bReadyWorld = { false };
	f32_t							m_fRoofCutLocal = { 2.77f };

private:
	wstring_t						m_strModelPath = {};
	weak_ptr<CTransform>			m_pPlayerTransform;
	weak_ptr<CTransform>			m_pMouseTransform;

private:
	HRESULT Ready_Components();
	HRESULT	Ready_ConstantBuffer();

	HRESULT Bind_Shader();
	HRESULT Bind_ShaderResources();

public:
	static shared_ptr<CRoof_Cutaway> Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
	shared_ptr<CPrototype> Clone(void* pArg) override;
};

NS_END