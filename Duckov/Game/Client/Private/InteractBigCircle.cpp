#include "InteractBigCircle.h"

CInteractBigCircle::CInteractBigCircle(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
    :CPartObject{ pDevice,pContext }
{
}

HRESULT CInteractBigCircle::Initialize_Prototype()
{
    if (FAILED(__super::Initialize_Prototype()))
        return E_FAIL;
    return S_OK;
}

HRESULT CInteractBigCircle::Initialize(void* pArg)
{
    CInteractBigCircle::INTERATCBIGCIRCLE_DESC        InteractBigCircleDesc{};
    if (FAILED(__super::Initialize(&InteractBigCircleDesc)))
        return E_FAIL;

    if (FAILED(Ready_Components()))
        return E_FAIL;

    return S_OK;
}

void CInteractBigCircle::Priority_Update(f32_t fDeltaTime)
{
    __super::Priority_Update(fDeltaTime);
}

void CInteractBigCircle::Update(f32_t fDeltaTime)
{
    __super::Update(fDeltaTime);
}

void CInteractBigCircle::Late_Update(f32_t fDeltaTime)
{
    __super::Late_Update(fDeltaTime);
    CGameInstance::Get().Add_RenderGroup(RENDERID::NONALPHA_UI, dynamic_pointer_cast<CGameObject>(shared_from_this()));
}
HRESULT CInteractBigCircle::Render()
{
    if (FAILED(__super::Render()))
        return E_FAIL;

    if (FAILED(Bind_Shader()))
        return S_OK;

    if (FAILED(Bind_ShaderResources()))
        return S_OK;

    if (FAILED(m_pBufferCom->Bind_Resources()))
        return E_FAIL;

    if (FAILED(m_pBufferCom->Render()))
        return E_FAIL;

    return S_OK;
}
HRESULT CInteractBigCircle::Ready_Components()
{
    if (FAILED(__super::Add_Component(ETOUI(LEVEL::LOADING), Proto::Texture_InteractBigCircle,
        TEXT("Com_Texture"), m_pTextureCom)))
        return E_FAIL;

    if (FAILED(__super::Add_Component(ETOUI(LEVEL::STATIC), Proto::VIBuffer_Rect,
        TEXT("Com_Buffer"), m_pBufferCom)))
        return E_FAIL;

    if (FAILED(__super::Add_Component(ETOUI(LEVEL::STATIC), Proto::VS_VTXTEX_UI,
        TEXT("Com_VS"), m_pVS)))
        return E_FAIL;

    if (FAILED(__super::Add_Component(ETOUI(LEVEL::STATIC), Proto::PS_VTXTEX_NOLIGHT,
        TEXT("Com_PS"), m_pPS)))
        return E_FAIL;
    return S_OK;
}

HRESULT CInteractBigCircle::Bind_Shader(shared_ptr<CVertexShader> pVS, shared_ptr<CPixelShader> pPS)
{
    if (FAILED(m_pVS->Begin()))
        return E_FAIL;

    if (FAILED(m_pPS->Begin()))
        return E_FAIL;
    return S_OK;
}
HRESULT CInteractBigCircle::Bind_ShaderResources()
{
    if (FAILED(m_pCB->Bind_Vertex_ShaderResource(0, &m_tCBData)))
        return E_FAIL;

    if (FAILED(m_pCB->Bind_Pixel_ShaderResource(0, &m_tCBData)))
        return E_FAIL;

    if (FAILED(m_pTextureCom->Bind_Pixel_ShaderResource(0, 0)))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Bind_Sampler_Pixel_Shader(g_strSampler_Linear, 0)))
        return E_FAIL;
    return S_OK;
}
shared_ptr<CInteractBigCircle> CInteractBigCircle::Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
{
    auto pInstance = shared_ptr<CInteractBigCircle>(new CInteractBigCircle(pDevice, pContext));

    if (FAILED(pInstance->Initialize_Prototype()))
    {
        MSG_BOX("Create Failed : CInteractBigCircle");
        pInstance.reset();
    }

    return pInstance;
}

shared_ptr<CPrototype> CInteractBigCircle::Clone(void* pArg)
{
    auto pInstance = shared_ptr<CInteractBigCircle>(new CInteractBigCircle(*this));
    if (FAILED(pInstance->Initialize(pArg)))
    {
        MSG_BOX("Clone Failed : CInteractBigCircle");
        pInstance.reset();
    }
    return pInstance;
}