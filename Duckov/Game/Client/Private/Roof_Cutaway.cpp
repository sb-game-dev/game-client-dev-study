#include "Roof_Cutaway.h"

CRoof_Cutaway::CRoof_Cutaway(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
    :CGameObject{ pDevice,pContext }
{
}

HRESULT CRoof_Cutaway::Initialize_Prototype()
{
    if (FAILED(__super::Initialize_Prototype()))
        return E_FAIL;
    return S_OK;
}

HRESULT CRoof_Cutaway::Initialize(void* pArg)
{
    if (FAILED(__super::Initialize(pArg)))
        return E_FAIL;
    if (nullptr != pArg)
    {
        auto pDesc = static_cast<ROOFCUTAWAY_DESC*>(pArg);
        m_fRoofCutLocal = pDesc->fRoofCutHeight;
        m_strModelPath = pDesc->strModelPath;
        m_pPlayerTransform = pDesc->pPlayerTransform;
        m_pMouseTransform = pDesc->pMouseTransform;
    }

    if (FAILED(Ready_Components()))
        return E_FAIL;
    if (FAILED(Ready_ConstantBuffer()))
        return E_FAIL;
    return S_OK;
}

void CRoof_Cutaway::Priority_Update(f32_t fDeltaTime)
{
    __super::Priority_Update(fDeltaTime);
    if (false == m_bReadyWorld)
    {
        m_bReadyWorld = true;

        XMMATRIX matWorld = m_pTransformCom->Get_World();
        XMMATRIX matNoTrans = matWorld;
        matNoTrans.r[3] = XMVectorSet(0.f, 0.f, 0.f, 1.f);

        XMStoreFloat4x4(&m_tCBData.mat_World, matWorld);
        XMStoreFloat4x4(&m_tCBData.mat_WorldInvTranspose, XMMatrixTranspose(XMMatrixInverse(nullptr, matNoTrans)));

        f32_t fBaseY = XMVectorGetY(m_pTransformCom->Get_State(STATE::POSITION));
        f32_t fScaleY = XMVectorGetX(XMVector3Length(m_pTransformCom->Get_State(STATE::UP)));
        m_vRoofCutHeight.x = fBaseY + m_fRoofCutLocal * fScaleY;
    }
}

void CRoof_Cutaway::Update(f32_t fDeltaTime)
{
    __super::Update(fDeltaTime);
}

void CRoof_Cutaway::Late_Update(f32_t fDeltaTime)
{
    __super::Late_Update(fDeltaTime);
    vector_t vCam = CGameInstance::Get().Get_CamPosition();
    vector_t vPos = m_pTransformCom->Get_State(STATE::POSITION);

    if (XMVectorGetX(XMVector3LengthSq(vPos - vCam)) > 100.f * 100.f)
        return;
    CGameInstance::Get().Add_RenderGroup(RENDERID::NONALPHA, static_pointer_cast<CGameObject>(shared_from_this()));
}

HRESULT CRoof_Cutaway::Render()
{
    if (FAILED(__super::Render()))
        return E_FAIL;

    if (FAILED(Bind_Shader()))
        return E_FAIL;
    if (FAILED(Bind_ShaderResources()))
        return E_FAIL;

    uint32_t    iNumMeshes = m_pModelCom->Get_NumMeshes();
    for (uint32_t i = 0; i < iNumMeshes; ++i)
    {
        if (FAILED(m_pModelCom->Bind_BoneMatrix(i, 2)))
            return E_FAIL;
        if (FAILED(m_pModelCom->Bind_Material(i, ModelFile::TEXTURE_TYPE::DIFFUSE, 0, 0)))
            return E_FAIL;

        //if (FAILED(m_pModelCom->Bind_Material(i, aiTextureType_NORMALS, 0, 1)))
        //    return E_FAIL;

        if (FAILED(m_pModelCom->Render(i)))
            return E_FAIL;
    }

    float4_t vNoCut = { 1e6f ,1e6f ,1e6f ,1e6f };
    m_pCB_RoofCutHeight->Bind_Pixel_ShaderResource(8, &vNoCut);

    return S_OK;
}


HRESULT CRoof_Cutaway::Ready_Components()
{
    if (FAILED(__super::Add_Component(ETOUI(m_iLevelIndex), m_strModelPath,
        TEXT("Com_Model"), m_pModelCom)))
        return E_FAIL;


    if (FAILED(__super::Add_Component(ETOUI(LEVEL::STATIC), Proto::VS_MODEL,
        TEXT("Com_VS"), m_pVSCom)))
        return E_FAIL;

    if (FAILED(__super::Add_Component(ETOUI(LEVEL::STATIC), Proto::PS_MODEL,
        TEXT("Com_PS"), m_pPSCom)))
        return E_FAIL;
    return S_OK;
}

HRESULT CRoof_Cutaway::Ready_ConstantBuffer()
{
    XMMATRIX matNoTrans = m_pTransformCom->Get_World();
    matNoTrans.r[3] = XMVectorSet(0.f, 0.f, 0.f, 1.f);
    XMMATRIX matWorldInvTranspos = XMMatrixTranspose(XMMatrixInverse(nullptr, matNoTrans));

    XMStoreFloat4x4(&m_tCBData.mat_World, m_pTransformCom->Get_World());
    XMStoreFloat4x4(&m_tCBData.mat_WorldInvTranspose, (matWorldInvTranspos));

    m_pCB = CConstantBuffer::Create(m_pDevice, m_pContext, &m_tCBData, sizeof(m_tCBData));
    if (nullptr == m_pCB)
        return E_FAIL;

    m_pCB_RoofCutHeight = CConstantBuffer::Create(m_pDevice, m_pContext, &m_vRoofCutHeight, sizeof(m_vRoofCutHeight));
    if (nullptr == m_pCB_RoofCutHeight)
        return E_FAIL;

    return S_OK;
}

HRESULT CRoof_Cutaway::Bind_Shader()
{
    if (FAILED(m_pVSCom->Begin()))
        return E_FAIL;
    if (FAILED(m_pPSCom->Begin()))
        return E_FAIL;
    return S_OK;
}

HRESULT CRoof_Cutaway::Bind_ShaderResources()
{
    if (FAILED(m_pCB->Bind_Vertex_ShaderResource(ETOUI(VSLOT::WORLD), &m_tCBData)))
        return E_FAIL;
    auto pPlayerTransform = m_pPlayerTransform.lock();
    auto pMouseTransform = m_pMouseTransform.lock();
    if (nullptr != pPlayerTransform && nullptr != pMouseTransform)
    {
        auto pMyPos = m_pTransformCom->Get_State(STATE::POSITION);
        auto pPlayerPos = pPlayerTransform->Get_State(STATE::POSITION);
        auto pMousePos = pMouseTransform->Get_State(STATE::POSITION);
        if (XMVectorGetX(XMVector3LengthSq(pMyPos - pPlayerPos)) < 10.f * 10.f
            || XMVectorGetX(XMVector3LengthSq(pMyPos - pMousePos)) < 10.f * 10.f)
        {
            if (FAILED(m_pCB_RoofCutHeight->Bind_Pixel_ShaderResource(8, &m_vRoofCutHeight)))
                return E_FAIL;
        }
    }
    return S_OK;
}

shared_ptr<CRoof_Cutaway> CRoof_Cutaway::Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
{
    auto pInstance = shared_ptr<CRoof_Cutaway>(new CRoof_Cutaway(pDevice, pContext));

    if (FAILED(pInstance->Initialize_Prototype()))
    {
        MSG_BOX("Create Failed : CRoof_Cutaway");
        pInstance.reset();
    }
    return pInstance;
}

shared_ptr<CPrototype> CRoof_Cutaway::Clone(void* pArg)
{
    auto pInstance = shared_ptr<CRoof_Cutaway>(new CRoof_Cutaway(*this));

    if (FAILED(pInstance->Initialize(pArg)))
    {
        MSG_BOX("Clone Failed : CRoof_Cutaway");
        pInstance.reset();
    }
    return pInstance;
}
