#pragma once
#include "Client_Defines.h"
#include "PartObject.h"

NS_BEGIN(Client)

class CInteractSmallCircle : public CPartObject
{
public:
	typedef struct tagInteractSmallCircleDesc : public CPartObject::PARTOBJECT_DESC
	{
		shared_ptr<CTransform>	pPlayerTransform = { nullptr };
		shared_ptr<class CInven>	pInven = { nullptr };
	}INTERATCSMALLCIRCLE_DESC;
private:
	CInteractSmallCircle(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
public:
	virtual ~CInteractSmallCircle() = default;

public:
	virtual		HRESULT		Initialize_Prototype() override;
	virtual		HRESULT		Initialize(void* pArg) override;
	virtual		void		Priority_Update(f32_t fDeltaTime)override;
	virtual		void		Update(f32_t fDeltaTime)override;
	virtual		void		Late_Update(f32_t fDeltaTime)override;
	virtual		HRESULT		Render() override;

private:
	shared_ptr<CTexture>			m_pTextureCom = { nullptr };
	shared_ptr<CVIBuffer_Rect>		m_pBufferCom = { nullptr };
	shared_ptr<CVertexShader>		m_pVS = { nullptr };
	shared_ptr<CPixelShader>		m_pPS = { nullptr };

	weak_ptr<CTransform>			m_pPlayerTransform;
	weak_ptr<class CInven>			m_pInven;

private:
	f32_t   m_fTime = { 0.f };
	f32_t   m_fMinRadius = { 10.f };
	f32_t   m_fMaxRadius = { 15.f };
	f32_t   m_fScaleSpeed = { 6.f };

private:
	HRESULT Ready_Components();
	HRESULT Ready_ConstantBuffer();

private:
	virtual HRESULT Bind_Shader(shared_ptr<CVertexShader> pVS = nullptr, shared_ptr<CPixelShader> pPS = nullptr);
	virtual HRESULT Bind_ShaderResources();

public:
	static shared_ptr<CInteractSmallCircle> Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
	virtual shared_ptr<CPrototype> Clone(void* pArg) override;

};

NS_END