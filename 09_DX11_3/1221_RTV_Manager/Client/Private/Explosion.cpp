#include "Explosion.h"

#include "GameInstance.h"

CExplosion::CExplosion(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
    : CGameObject { pDevice, pContext }
{
}

HRESULT CExplosion::Initialize_Prototype()
{
    if (FAILED(__super::Initialize_Prototype()))
        return E_FAIL;

    /* 백그라운드 원형객체에 필요한 정보를 다 채워둔다. */



    return S_OK;
}

HRESULT CExplosion::Initialize(void* pArg)
{
    if (FAILED(__super::Initialize(pArg)))
        return E_FAIL;

    if (FAILED(Ready_Components()))
        return E_FAIL;

   /* m_pTransformCom->Set_State(STATE::POSITION, XMVectorSet(
        64.5f, 
        15.f, 
        64.5f, 
        1.f
    ));*/

    return S_OK;
}

void CExplosion::Priority_Update(f32_t fTimeDelta)
{
    __super::Priority_Update(fTimeDelta);
}

void CExplosion::Update(f32_t fTimeDelta)
{
    __super::Update(fTimeDelta);

    m_pVIBufferCom->Explosion(fTimeDelta);
}

void CExplosion::Late_Update(f32_t fTimeDelta)
{
    __super::Late_Update(fTimeDelta);


    /* 백그라운드가 화면에 그려져야하는 상황이라면 렌더러추가해준다. */
    CGameInstance::Get().Add_RenderGroup(RENDERGROUP::NONBLEND, dynamic_pointer_cast<CGameObject>(shared_from_this()));

}

HRESULT CExplosion::Render()
{
    if (FAILED(Begin_Draw()))
        return E_FAIL;        

    if (FAILED(m_pVIBufferCom->Render()))
        return E_FAIL;

    if (FAILED(End_Draw()))
        return E_FAIL;

    return S_OK;
}

HRESULT CExplosion::Ready_Components()
{
    if (FAILED(__super::Add_Component(ETOUI(LEVEL::GAMEPLAY), TEXT("Prototype_Component_Texture_Snow"),
        TEXT("Com_Texture"), m_pTextureCom)))
        return E_FAIL;

    if (FAILED(__super::Add_Component(ETOUI(LEVEL::GAMEPLAY), TEXT("Prototype_Component_VIBuffer_Instancing_Explosion"),
        TEXT("Com_VIBuffer"), m_pVIBufferCom)))
        return E_FAIL;

    if (FAILED(__super::Add_Component(ETOUI(LEVEL::GAMEPLAY), TEXT("Prototype_Component_VS_Particle_Point"),
        TEXT("Com_VS"), m_pVSCom)))
        return E_FAIL;

    if (FAILED(__super::Add_Component(ETOUI(LEVEL::GAMEPLAY), TEXT("Prototype_Component_GS_Particle"),
        TEXT("Com_GS"), m_pGSCom)))
        return E_FAIL;

    if (FAILED(__super::Add_Component(ETOUI(LEVEL::GAMEPLAY), TEXT("Prototype_Component_PS_Particle"),
        TEXT("Com_PS"), m_pPSCom)))
        return E_FAIL;



    return S_OK;
}

HRESULT CExplosion::Bind_Shader()
{
    if (FAILED(m_pVSCom->Begin()))
        return E_FAIL;

    if (FAILED(m_pGSCom->Begin()))
        return E_FAIL;

    if (FAILED(m_pPSCom->Begin()))
        return E_FAIL;

    return S_OK;
}

HRESULT CExplosion::Bind_ShaderResources()
{
    if (FAILED(m_pTextureCom->Bind_Pixel_ShaderResources(0)))
        return E_FAIL;

    if (FAILED(m_pTransformCom->Bind_Vertex_ShaderResource(ETOUI(VSLOT::WORLD))))
        return E_FAIL;

    return S_OK;
}

HRESULT CExplosion::Begin_Draw()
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

HRESULT CExplosion::End_Draw()
{
    if (FAILED(CGameInstance::Get().Bind_BlendState(g_strBS_Default)))
        return E_FAIL;

    m_pContext->GSSetShader(nullptr, nullptr, 0);

    return S_OK;
}

shared_ptr<CExplosion> CExplosion::Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
{
    auto pInstance = shared_ptr<CExplosion>(new CExplosion(pDevice, pContext));

    if (FAILED(pInstance->Initialize_Prototype()))
    {
        MSG_BOX("Failed to Created : CExplosion");
        pInstance.reset();
    }

    return pInstance;
}


shared_ptr<CPrototype> CExplosion::Clone(void* pArg)
{
    shared_ptr<CExplosion> pInstance = shared_ptr<CExplosion>(new CExplosion(*this));

    if (FAILED(pInstance->Initialize(pArg)))
    {
        MSG_BOX("Failed to Cloned : CExplosion");
        pInstance.reset();
    }

    return pInstance;
}