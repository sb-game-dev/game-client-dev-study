#include "Snow.h"

#include "GameInstance.h"

CSnow::CSnow(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
    : CGameObject { pDevice, pContext }
{
}

HRESULT CSnow::Initialize_Prototype()
{
    if (FAILED(__super::Initialize_Prototype()))
        return E_FAIL;

    /* 백그라운드 원형객체에 필요한 정보를 다 채워둔다. */



    return S_OK;
}

HRESULT CSnow::Initialize(void* pArg)
{
    if (FAILED(__super::Initialize(pArg)))
        return E_FAIL;

    if (FAILED(Ready_Components()))
        return E_FAIL;

    m_pTransformCom->Set_State(STATE::POSITION, XMVectorSet(
        64.5f, 
        15.f, 
        64.5f, 
        1.f
    ));

    return S_OK;
}

void CSnow::Priority_Update(f32_t fTimeDelta)
{
    __super::Priority_Update(fTimeDelta);
}

void CSnow::Update(f32_t fTimeDelta)
{
    __super::Update(fTimeDelta);

    m_pVIBufferCom->Drop(fTimeDelta);
}

void CSnow::Late_Update(f32_t fTimeDelta)
{
    __super::Late_Update(fTimeDelta);


    /* 백그라운드가 화면에 그려져야하는 상황이라면 렌더러추가해준다. */
    CGameInstance::Get().Add_RenderGroup(RENDERGROUP::NONBLEND, dynamic_pointer_cast<CGameObject>(shared_from_this()));

}

HRESULT CSnow::Render()
{
    if (FAILED(Begin_Draw()))
        return E_FAIL;        

    if (FAILED(m_pVIBufferCom->Render()))
        return E_FAIL;

    if (FAILED(End_Draw()))
        return E_FAIL;

    return S_OK;
}

HRESULT CSnow::Ready_Components()
{
    if (FAILED(__super::Add_Component(ETOUI(LEVEL::GAMEPLAY), TEXT("Prototype_Component_Texture_Snow"),
        TEXT("Com_Texture"), m_pTextureCom)))
        return E_FAIL;

    if (FAILED(__super::Add_Component(ETOUI(LEVEL::GAMEPLAY), TEXT("Prototype_Component_VIBuffer_Instancing_Snow"),
        TEXT("Com_VIBuffer"), m_pVIBufferCom)))
        return E_FAIL;

    if (FAILED(__super::Add_Component(ETOUI(LEVEL::GAMEPLAY), TEXT("Prototype_Component_VS_Particle_Rect"),
        TEXT("Com_VS"), m_pVSCom)))
        return E_FAIL;

    if (FAILED(__super::Add_Component(ETOUI(LEVEL::GAMEPLAY), TEXT("Prototype_Component_PS_Particle"),
        TEXT("Com_PS"), m_pPSCom)))
        return E_FAIL;



    return S_OK;
}

HRESULT CSnow::Bind_Shader()
{
    if (FAILED(m_pVSCom->Begin()))
        return E_FAIL;

    if (FAILED(m_pPSCom->Begin()))
        return E_FAIL;

    return S_OK;
}

HRESULT CSnow::Bind_ShaderResources()
{
    if (FAILED(m_pTextureCom->Bind_Pixel_ShaderResources(0)))
        return E_FAIL;

    if (FAILED(m_pTransformCom->Bind_Vertex_ShaderResource(ETOUI(VSLOT::WORLD))))
        return E_FAIL;

    return S_OK;
}

HRESULT CSnow::Begin_Draw()
{
    if (FAILED(Bind_Shader()))
        return E_FAIL;

    if (FAILED(Bind_ShaderResources()))
        return E_FAIL;

    if (FAILED(m_pVIBufferCom->Bind_Resources()))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Bind_BlendState(g_strBS_AlphaBlend)))
        return E_FAIL;

    return S_OK;
}

HRESULT CSnow::End_Draw()
{
    if (FAILED(CGameInstance::Get().Bind_BlendState(g_strBS_Default)))
        return E_FAIL;

    return S_OK;
}

shared_ptr<CSnow> CSnow::Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
{
    auto pInstance = shared_ptr<CSnow>(new CSnow(pDevice, pContext));

    if (FAILED(pInstance->Initialize_Prototype()))
    {
        MSG_BOX("Failed to Created : CSnow");
        pInstance.reset();
    }

    return pInstance;
}


shared_ptr<CPrototype> CSnow::Clone(void* pArg)
{
    shared_ptr<CSnow> pInstance = shared_ptr<CSnow>(new CSnow(*this));

    if (FAILED(pInstance->Initialize(pArg)))
    {
        MSG_BOX("Failed to Cloned : CSnow");
        pInstance.reset();
    }

    return pInstance;
}