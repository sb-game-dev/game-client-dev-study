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

private:	
	ComPtr<ID3D11Device>				m_pDevice = { nullptr };
	ComPtr<ID3D11DeviceContext>			m_pContext = { nullptr };
	map<const wstring_t, shared_ptr<CRenderTarget>>			m_RenderTargets;

private:
	shared_ptr<CRenderTarget> Find_RenderTarget(const wstring_t& strTargetTag);

public:
	static unique_ptr<CTarget_Manager> Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
};

NS_END