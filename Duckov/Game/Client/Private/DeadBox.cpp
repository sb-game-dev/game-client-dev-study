#include "DeadBox.h"
#include "UI_HpBar.h"

CDeadBox::CDeadBox(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
    :CGameObject(pDevice, pContext)
{
}

HRESULT CDeadBox::Initialize_Prototype()
{
    if (FAILED(__super::Initialize_Prototype()))
        return E_FAIL;
    return S_OK;
}

HRESULT CDeadBox::Initialize(void* pArg)
{
    if (FAILED(__super::Initialize(pArg)))
        return E_FAIL;

    if (nullptr != pArg)
    {
        auto        pDesc = static_cast<CDeadBox::DEADBOX_DESC*>(pArg);
        m_eDeadBox_Type = pDesc->eDeadBox_Type;
    }

    if (FAILED(Ready_Components()))
        return E_FAIL;

    if (FAILED(Ready_ConstantBuffer()))
        return E_FAIL;
    return S_OK;
}

void CDeadBox::Priority_Update(f32_t fDeltaTime)
{
    __super::Priority_Update(fDeltaTime);
}

void CDeadBox::Update(f32_t fDeltaTime)
{
    __super::Update(fDeltaTime);
}
void CDeadBox::Late_Update(f32_t fDeltaTime)
{
    __super::Late_Update(fDeltaTime);

    CGameInstance::Get().Add_RenderGroup(RENDERID::PLAYER, static_pointer_cast<CGameObject>(shared_from_this()));
}

HRESULT CDeadBox::Render()
{
    if (FAILED(__super::Render()))
        return E_FAIL;

    if (FAILED(Bind_Shader()))
        return E_FAIL;

    if (FAILED(Bind_ShaderResources()))
        return E_FAIL;

    uint32_t iNumMeshes = m_pModelCom->Get_NumMeshes();
    for (uint32_t i = 0; i < iNumMeshes; ++i)
    {
        if (FAILED(m_pModelCom->Bind_BoneMatrix(i, 2)))
            return E_FAIL;

        if (FAILED(m_pModelCom->Bind_Material(i, ModelFile::TEXTURE_TYPE::DIFFUSE, 0, 0)))
            return E_FAIL;

        if (FAILED(m_pModelCom->Render(i)))
            return E_FAIL;
    }

    return S_OK;
}



HRESULT CDeadBox::Ready_Components()
{
    if (m_eDeadBox_Type == DEADBOX_TYPE::BBQ)
    {
        if (FAILED(__super::Add_Component(ETOUI(m_iLevelIndex), Proto::Model_BBQ,
            TEXT("Com_Model"), m_pModelCom)))
            return E_FAIL;
    }
    else if (m_eDeadBox_Type == DEADBOX_TYPE::BOX)
    {
        if (FAILED(__super::Add_Component(ETOUI(m_iLevelIndex), Proto::Model_DeadBox,
            TEXT("Com_Model"), m_pModelCom)))
            return E_FAIL;
    }
    else
        return E_FAIL;

    if (FAILED(__super::Add_Component(ETOUI(LEVEL::STATIC), Proto::VS_MODEL,
        TEXT("Com_VS"), m_pVSCom)))
        return E_FAIL;

    if (FAILED(__super::Add_Component(ETOUI(LEVEL::STATIC), Proto::PS_MODEL,
        TEXT("Com_PS"), m_pPSCom)))
        return E_FAIL;

    return S_OK;
}

HRESULT CDeadBox::Ready_ConstantBuffer()
{
    m_pCB = CConstantBuffer::Create(m_pDevice, m_pContext, &m_tCBData, sizeof(m_tCBData));
    if (nullptr == m_pCB)
        return E_FAIL;
    return S_OK;
}

HRESULT CDeadBox::Update_ConstantBuffer()
{
    XMMATRIX matNoTrans = XMLoadFloat4x4(m_pTransformCom->Get_WorldMatrixPtr());
    XMStoreFloat4x4(&m_tCBData.mat_World, matNoTrans);

    matNoTrans.r[3] = XMVectorSet(0.f, 0.f, 0.f, 1.f);
    XMMATRIX matWorldInvTranspos = XMMatrixTranspose(XMMatrixInverse(nullptr, matNoTrans));
    XMStoreFloat4x4(&m_tCBData.mat_WorldInvTranspose, matWorldInvTranspos);
    return S_OK;
}

HRESULT CDeadBox::Bind_Shader()
{
    if (FAILED(m_pVSCom->Begin()))
        return E_FAIL;
    if (FAILED(m_pPSCom->Begin()))
        return E_FAIL;
    return S_OK;
}

HRESULT CDeadBox::Bind_ShaderResources()
{
    Update_ConstantBuffer();
    m_pCB->Bind_Vertex_ShaderResource(ETOUI(VSLOT::WORLD), &m_tCBData);
    return S_OK;
}



shared_ptr<CDeadBox> CDeadBox::Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
{
    auto pInstance = shared_ptr<CDeadBox>(new CDeadBox(pDevice, pContext));

    if (FAILED(pInstance->Initialize_Prototype()))
    {
        MSG_BOX("Create Failed : CDeadBox");
        pInstance.reset();
    }
    return pInstance;
}

shared_ptr<CPrototype> CDeadBox::Clone(void* pArg)
{
    auto pInstance = shared_ptr<CDeadBox>(new CDeadBox(*this));

    if (FAILED(pInstance->Initialize(pArg)))
    {
        MSG_BOX("Clone Failed : CDeadBox");
        pInstance.reset();
    }
    return pInstance;
}
