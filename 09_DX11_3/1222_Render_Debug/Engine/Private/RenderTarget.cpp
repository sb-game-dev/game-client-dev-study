#include "RenderTarget.h"

#include "GameInstance.h"


CRenderTarget::CRenderTarget(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
    : m_pDevice { pDevice }
    , m_pContext { pContext }
{
}

CRenderTarget::~CRenderTarget()
{
	SaveDDSTextureToFile(m_pContext.Get(), m_pTexture2D.Get(), TEXT("../Bin/Diffuse.dds"));
}

HRESULT CRenderTarget::Initialize(uint32_t iWidth, uint32_t iHeight, DXGI_FORMAT ePixelFormat, const float4_t& vClearColor)
{
    D3D11_TEXTURE2D_DESC        TextureDesc{};

	TextureDesc.Width = iWidth;
	TextureDesc.Height = iHeight;
	TextureDesc.MipLevels = 1;
	TextureDesc.ArraySize = 1;
	TextureDesc.Format = ePixelFormat;

	TextureDesc.SampleDesc.Quality = 0;
	TextureDesc.SampleDesc.Count = 1;
	
	TextureDesc.Usage = D3D11_USAGE_DEFAULT;	
	TextureDesc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;		
	TextureDesc.CPUAccessFlags = 0;
	TextureDesc.MiscFlags = 0;

	if (FAILED(m_pDevice->CreateTexture2D(&TextureDesc, nullptr, &m_pTexture2D)))
		return E_FAIL;

	if (FAILED(m_pDevice->CreateRenderTargetView(m_pTexture2D.Get(), nullptr, &m_pRTV)))
		return E_FAIL;

	if (FAILED(m_pDevice->CreateShaderResourceView(m_pTexture2D.Get(), nullptr, &m_pSRV)))
		return E_FAIL;

	m_vClearColor = vClearColor;

    return S_OK;
}

#ifdef _DEBUG
HRESULT CRenderTarget::Ready_Debug(f32_t fX, f32_t fY, f32_t fSizeX, f32_t fSizeY)
{
	

	XMStoreFloat4x4(&m_WorldMatrix,
		XMMatrixScaling(fSizeX, fSizeY, 1.f) * XMMatrixTranslation(fX - CGameInstance::Get().Get_ViewportSize().x * 0.5f, -fY + CGameInstance::Get().Get_ViewportSize().y * 0.5f, 0.f));
	
	m_pCB = CConstantBuffer::Create(m_pDevice, m_pContext, &m_WorldMatrix, sizeof m_WorldMatrix);

	if (nullptr == m_pCB)
		return E_FAIL;

	return S_OK;
}
HRESULT CRenderTarget::Render(shared_ptr<class CVIBuffer_Rect> pVIBuffer)
{
	m_pCB->Bind_Vertex_ShaderResource(0, &m_WorldMatrix);

	m_pContext->PSSetShaderResources(0, 1, m_pSRV.GetAddressOf());

	return pVIBuffer->Render();
}

#endif

shared_ptr<CRenderTarget> CRenderTarget::Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext, uint32_t iWidth, uint32_t iHeight, DXGI_FORMAT ePixelFormat, const float4_t& vClearColor)
{
	auto pInstance = shared_ptr<CRenderTarget>(new CRenderTarget(pDevice, pContext));

	if (FAILED(pInstance->Initialize(iWidth, iHeight, ePixelFormat, vClearColor)))
	{
		MSG_BOX("Failed to Created : CRenderTarget");
		pInstance.reset();
	}

	return pInstance;
}
