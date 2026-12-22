#pragma once

#include "RenderTarget.h"

NS_BEGIN(Engine)

class CTarget_Manager final 
{
private:
	CTarget_Manager(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);

public:
	~CTarget_Manager() = default;

public:
	HRESULT Add_RenderTarget(const wstring_t& strTargetTag, uint32_t iWidth, uint32_t iHeight, DXGI_FORMAT ePixelFormat, const float4_t& vClearColor);
	HRESULT Add_MRT(const wstring_t& strMRTTag, const wstring_t& strTargetTag);
	HRESULT Begin_MRT(const wstring_t& strMRTTag);
	HRESULT End_MRT();

#ifdef _DEBUG
public:
	HRESULT Ready_Debug(const wstring_t& strTargetTag, f32_t fX, f32_t fY, f32_t fSizeX, f32_t fSizeY);
	HRESULT Render_Debug(const wstring_t& strMRTTag, shared_ptr<CVIBuffer_Rect> pVIBuffer);
#endif

private:	
	ComPtr<ID3D11Device>				m_pDevice = { nullptr };
	ComPtr<ID3D11DeviceContext>			m_pContext = { nullptr };
	map<const wstring_t, shared_ptr<CRenderTarget>>			m_RenderTargets;
	map<const wstring_t, list<shared_ptr<CRenderTarget>>>	m_MRTs;

private:
	ComPtr<ID3D11RenderTargetView>			m_pBackBufferRTV = { nullptr };
	ComPtr<ID3D11DepthStencilView>			m_pOriginalDSV = { nullptr };
private:
	shared_ptr<CRenderTarget> Find_RenderTarget(const wstring_t& strTargetTag);
	list<shared_ptr<CRenderTarget>>* Find_MRT(const wstring_t& strMRTTag);

public:
	static unique_ptr<CTarget_Manager> Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
};

NS_END