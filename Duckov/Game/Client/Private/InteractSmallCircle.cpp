#include "InteractSmallCircle.h"
#include "Inven.h"

CInteractSmallCircle::CInteractSmallCircle(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
    :CPartObject{ pDevice,pContext }
{
}

HRESULT CInteractSmallCircle::Initialize_Prototype()
{
    if (FAILED(__super::Initialize_Prototype()))
        return E_FAIL;
    return S_OK;
}

HRESULT CInteractSmallCircle::Initialize(void* pArg)
{
    if (FAILED(__super::Initialize(pArg)))
        return E_FAIL;

    if (nullptr != pArg)
    {
        auto InteractSmallCircleDesc = static_cast<INTERATCSMALLCIRCLE_DESC*>(pArg);
        m_pPlayerTransform = InteractSmallCircleDesc->pPlayerTransform;
        m_pInven = InteractSmallCircleDesc->pInven;
    }


    if (FAILED(Ready_Components()))
        return E_FAIL;

    return S_OK;
}

void CInteractSmallCircle::Priority_Update(f32_t fDeltaTime)
{
    __super::Priority_Update(fDeltaTime);
}

void CInteractSmallCircle::Update(f32_t fDeltaTime)
{
    __super::Update(fDeltaTime);
}

void CInteractSmallCircle::Late_Update(f32_t fDeltaTime)
{
    if (true == m_pInven.lock()->Is_Open())
        return;
    __super::Late_Update(fDeltaTime);
    vector_t vPos = m_pParentTransformCom->Get_State(STATE::POSITION);

    auto pPlayerTransform = m_pPlayerTransform.lock();
    if (nullptr != pPlayerTransform)
    {
        auto vPlayerPos = pPlayerTransform->Get_State(STATE::POSITION);
        if (XMVectorGetX(XMVector3Length(vPlayerPos - vPos)) > 20.f)
            return;
        matrix_t matVP = CGameInstance::Get().Get_Perspective_Transform(D3DTS::VIEW) * CGameInstance::Get().Get_Perspective_Transform(D3DTS::PROJ);
        vector_t vNDC = XMVector3TransformCoord(vPos, matVP);

        f32_t x = XMVectorGetX(vNDC) * g_iWinSizeX * 0.5f;
        f32_t y = XMVectorGetY(vNDC) * g_iWinSizeY * 0.5f;

        m_pTransformCom->Set_State(STATE::POSITION, XMVectorSet(x, y, 0.5f, 1.f));

        m_fTime += fDeltaTime;

        f32_t t, fDiameter;
        if (XMVectorGetX(XMVector3Length(vPlayerPos - vPos)) < g_fPlayerCloseUI)
        {
            fDiameter = m_fMaxRadius;
        }
        else
        {
            t = cosf(m_fTime * m_fScaleSpeed) * 0.5f + 0.5f;
            fDiameter = m_fMaxRadius + (m_fMinRadius - m_fMaxRadius) * t;
        }
        m_pTransformCom->Set_Scale(fDiameter, fDiameter, 1.f);

        CGameInstance::Get().Add_RenderGroup(RENDERID::ALPHA_UI, dynamic_pointer_cast<CGameObject>(shared_from_this()));
    }

}
HRESULT CInteractSmallCircle::Render()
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
HRESULT CInteractSmallCircle::Ready_Components()
{
    if (FAILED(__super::Add_Component(ETOUI(LEVEL::STATIC), Proto::Texture_InteractSmallCircle,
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

HRESULT CInteractSmallCircle::Bind_Shader(shared_ptr<CVertexShader> pVS, shared_ptr<CPixelShader> pPS)
{
    if (FAILED(m_pVS->Begin()))
        return E_FAIL;

    if (FAILED(m_pPS->Begin()))
        return E_FAIL;
    return S_OK;
}
HRESULT CInteractSmallCircle::Bind_ShaderResources()
{
    if (FAILED(m_pTextureCom->Bind_Pixel_ShaderResource(0, 0)))
        return E_FAIL;

    if (FAILED(__super::Bind_Vertex_ShaderResource(0, m_pTransformCom->Get_World())))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Bind_Sampler_Pixel_Shader(g_strSampler_Linear, 0)))
        return E_FAIL;
    return S_OK;
}
shared_ptr<CInteractSmallCircle> CInteractSmallCircle::Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
{
    auto pInstance = shared_ptr<CInteractSmallCircle>(new CInteractSmallCircle(pDevice, pContext));

    if (FAILED(pInstance->Initialize_Prototype()))
    {
        MSG_BOX("Create Failed : CInteractSmallCircle");
        pInstance.reset();
    }

    return pInstance;
}

shared_ptr<CPrototype> CInteractSmallCircle::Clone(void* pArg)
{
    auto pInstance = shared_ptr<CInteractSmallCircle>(new CInteractSmallCircle(*this));
    if (FAILED(pInstance->Initialize(pArg)))
    {
        MSG_BOX("Clone Failed : CInteractSmallCircle");
        pInstance.reset();
    }
    return pInstance;
}