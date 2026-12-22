#include "Renderer.h"


#include "GameInstance.h"
#include "GameObject.h"

CRenderer::CRenderer(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
    : m_pDevice { pDevice }
    , m_pContext { pContext }
{

}

HRESULT CRenderer::Initialize()
{
    float2_t    vViewportSize = CGameInstance::Get().Get_ViewportSize();

    /* For.Target_Diffuse */
    if (FAILED(CGameInstance::Get().Add_RenderTarget(TEXT("Target_Diffuse"), vViewportSize.x, vViewportSize.y, DXGI_FORMAT_R8G8B8A8_UNORM, float4_t(1.f, 1.f, 1.f, 1.f))))
        return E_FAIL;

    /* For.Target_Normal */
    if (FAILED(CGameInstance::Get().Add_RenderTarget(TEXT("Target_Normal"), vViewportSize.x, vViewportSize.y, DXGI_FORMAT_R16G16B16A16_UNORM, float4_t(1.f, 1.f, 1.f, 1.f))))
        return E_FAIL;

    /* For.Target_Shade */
    if (FAILED(CGameInstance::Get().Add_RenderTarget(TEXT("Target_Shade"), vViewportSize.x, vViewportSize.y, DXGI_FORMAT_R16G16B16A16_UNORM, float4_t(1.f, 1.f, 1.f, 1.f))))
        return E_FAIL;

    /* For.MRT_GameObjects */
    if (CGameInstance::Get().Add_MRT(TEXT("MRT_GameObjects"), TEXT("Target_Diffuse")))
        return E_FAIL;

    if (CGameInstance::Get().Add_MRT(TEXT("MRT_GameObjects"), TEXT("Target_Normal")))
        return E_FAIL;

    /* For.MRT_LightAcc */
    if (CGameInstance::Get().Add_MRT(TEXT("MRT_LightAcc"), TEXT("Target_Shade")))
        return E_FAIL;

    m_pVIBuffer = CVIBuffer_Rect::Create(m_pDevice, m_pContext);
    if (nullptr == m_pVIBuffer)
        return E_FAIL;

    m_pVS = CVertexShader::Create(m_pDevice, m_pContext, TEXT("../../EngineSDK/hlsl/VS_Deferred.hlsl"), VTXPOSTEX::ElementDesc, VTXPOSTEX::iNumElments);
    if (nullptr == m_pVS)
        return E_FAIL;

    m_pPS[ETOUI(DEFERRED_PS::DEBUG)] = CPixelShader::Create(m_pDevice, m_pContext, TEXT("../../EngineSDK/hlsl/PS_Deferred.hlsl"), "main_debug");
    if (nullptr == m_pPS[ETOUI(DEFERRED_PS::DEBUG)])
        return E_FAIL;


#ifdef _DEBUG
    if (FAILED(CGameInstance::Get().Ready_RT_Debug(TEXT("Target_Diffuse"), 150.f, 150.f, 300.f, 300.f)))
        return E_FAIL;
    if (FAILED(CGameInstance::Get().Ready_RT_Debug(TEXT("Target_Normal"), 150.f, 450.f, 300.f, 300.f)))
        return E_FAIL;
    if (FAILED(CGameInstance::Get().Ready_RT_Debug(TEXT("Target_Shade"), 450.f, 150.f, 300.f, 300.f)))
        return E_FAIL;

       

#endif

    return S_OK;
}

HRESULT CRenderer::Add_RenderGroup(RENDERGROUP eGroupID, shared_ptr<class CGameObject> pRenderObject)
{
    if (eGroupID >= RENDERGROUP::END)
        return E_FAIL;

    m_RenderGroups[ETOUI(eGroupID)].push_back(pRenderObject);

    return S_OK;
}

HRESULT CRenderer::Draw()
{
    if (FAILED(Render_Priority()))
        return E_FAIL;

    if (FAILED(Render_NonBlend()))
        return E_FAIL;

    if (FAILED(Render_Blend()))
        return E_FAIL;

    if (FAILED(Render_UI()))
        return E_FAIL;

#ifdef _DEBUG
    if (FAILED(Render_Debug()))
        return E_FAIL;
#endif

    return S_OK;
}

HRESULT CRenderer::Render_Priority()
{
    for (auto& pRenderObject : m_RenderGroups[ETOUI(RENDERGROUP::PRIORITY)])
    {
        if (nullptr != pRenderObject)
            pRenderObject->Render();
    }

    m_RenderGroups[ETOUI(RENDERGROUP::PRIORITY)].clear();

    return S_OK;
}

HRESULT CRenderer::Render_NonBlend()
{
    /* Diffuse + Normal */
    if (FAILED(CGameInstance::Get().Begin_MRT(TEXT("MRT_GameObjects"))))
        return E_FAIL;

    CGameInstance::Get().Bind_Light_Pixel_ShaderResource(0, 0);

    for (auto& pRenderObject : m_RenderGroups[ETOUI(RENDERGROUP::NONBLEND)])
    {
        if (nullptr != pRenderObject)
            pRenderObject->Render();
    }

    m_RenderGroups[ETOUI(RENDERGROUP::NONBLEND)].clear();

    if (FAILED(CGameInstance::Get().End_MRT()))
        return E_FAIL;

    return S_OK;
}

HRESULT CRenderer::Render_Blend()
{
    for (auto& pRenderObject : m_RenderGroups[ETOUI(RENDERGROUP::BLEND)])
    {
        if (nullptr != pRenderObject)
            pRenderObject->Render();
    }

    m_RenderGroups[ETOUI(RENDERGROUP::BLEND)].clear();

    return S_OK;
}

HRESULT CRenderer::Render_UI()
{
    for (auto& pRenderObject : m_RenderGroups[ETOUI(RENDERGROUP::UI)])
    {
        if (nullptr != pRenderObject)
            pRenderObject->Render();
    }

    m_RenderGroups[ETOUI(RENDERGROUP::UI)].clear();

    return S_OK;
}

#ifdef _DEBUG

HRESULT CRenderer::Render_Debug()
{
    m_pVS->Begin();

    m_pPS[ETOUI(DEFERRED_PS::DEBUG)]->Begin();

    if (FAILED(m_pVIBuffer->Bind_Resources()))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Render_RT_Debug(TEXT("MRT_GameObjects"), m_pVIBuffer)))
        return E_FAIL;

    return S_OK;
}

#endif

unique_ptr<CRenderer> CRenderer::Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
{
    auto pInstance = unique_ptr<CRenderer>(new CRenderer(pDevice, pContext));

    if (FAILED(pInstance->Initialize()))
    {
        MSG_BOX("Failed to Created : CRenderer");
        pInstance.reset();
    }

    return pInstance;
}
