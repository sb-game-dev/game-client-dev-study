#include "SandBag.h"
#include "Body_TargetDummy.h"
#include "Helmet_TargetDummy.h"
#include "Armor_TargetDummy.h"
#include "Armor.h"
#include "Hill.h"
#include "UI_HpBar.h"
#include "Player.h"

CSandBag::CSandBag(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
    :CGameObject(pDevice, pContext)
{
}

HRESULT CSandBag::Initialize_Prototype()
{
    if (FAILED(__super::Initialize_Prototype()))
        return E_FAIL;
    return S_OK;
}

HRESULT CSandBag::Initialize(void* pArg)
{
    if (FAILED(__super::Initialize(pArg)))
        return E_FAIL;

    if (nullptr != pArg)
    {
        auto        pDesc = static_cast<CSandBag::SANDBAG_DESC*>(pArg);

    }

    if (FAILED(Ready_Components()))
        return E_FAIL;
    if (FAILED(Ready_ConstantBuffer()))
        return E_FAIL;

    m_bStatic = true;

    return S_OK;
}

void CSandBag::Priority_Update(f32_t fDeltaTime)
{
    __super::Priority_Update(fDeltaTime);
    if (false == m_bCheckActiveNavCell)
    {
        m_pCube_Collider->Update_Info();
        m_bCheckActiveNavCell = true;
        m_pNavigationCom->Get_CollisionCellIndices(m_pCube_Collider->Get_Info(), m_DeactiveCellIndices);

        for (const auto& CellIndex : m_DeactiveCellIndices)
            m_pNavigationCom->Add_DeActiveCnt(CellIndex);
    }
}

void CSandBag::Update(f32_t fDeltaTime)
{
    __super::Update(fDeltaTime);
    if (m_bBreak == true)
    {
        m_pModelCom->PlayAnimation(fDeltaTime);
        if (m_pModelCom->Is_Animation_Finished())
        {
            Set_Dead();
        }
    }
}
void CSandBag::Late_Update(f32_t fDeltaTime)
{
    __super::Late_Update(fDeltaTime);

    vector_t vCam = CGameInstance::Get().Get_CamPosition();
    vector_t vPos = m_pTransformCom->Get_State(STATE::POSITION);
    if (XMVectorGetX(XMVector3LengthSq(vPos - vCam)) > 100.f * 100.f)
        return;
    
    if (Is_InFrustum())
        CGameInstance::Get().Add_RenderGroup(RENDERID::NONALPHA, dynamic_pointer_cast<CGameObject>(shared_from_this()));
}

HRESULT CSandBag::Render()
{
    if (FAILED(__super::Render()))
        return E_FAIL;
    if (true == m_bTouched)
    {
        CGameInstance::Get().Bind_RasterizerState(g_strRS_Cull_Front);
        if (FAILED(Render_Mesh(m_pTransformCom->Get_World(), m_pVSTouchedCom, m_pPSTouchedCom)))
            return E_FAIL;
        CGameInstance::Get().Bind_RasterizerState(g_strRS_Default);
        m_bTouched = false;
    }

#ifdef _DEBUG
    m_pCube_Collider->Render_Collider(float4_t(0.f, 1.f, 0.f, 1.f));
#endif // _DEBUG

    return Render_Mesh(m_pTransformCom->Get_World(), m_pVSCom, m_pPSCom);
}



void CSandBag::CollisionEnter(shared_ptr<class CCollider> pOtherCollider)
{
    auto pOtherObject = pOtherCollider->Get_Owner().lock();
    if(false == m_bTouched && dynamic_pointer_cast<CPlayer>(pOtherObject))
        m_bTouched = true;
}

void CSandBag::Take_Damage(const DAMAGE_DESC& Desc)
{
    if (m_bBreak == true)
        return;
    m_fHP -= Desc.fDamage;
    if (m_fHP <= 0.f)
    {
        for (const auto& CellIndex : m_DeactiveCellIndices)
            m_pNavigationCom->Subtract_DeActiveCnt(CellIndex);
        m_pCube_Collider->Set_Active(false);
        m_bBreak = true;
    }
}


HRESULT CSandBag::Ready_Components()
{
    if (m_iLevelIndex == ETOUI(LEVEL::BASE))
    {
        if (FAILED(__super::Add_Component(m_iLevelIndex, Proto::Base1_Navigation, TEXT("Com_Navigation"), m_pNavigationCom)))
            return E_FAIL;
    }
    else if (m_iLevelIndex == ETOUI(LEVEL::ZEROZONE))
    {
        if (FAILED(__super::Add_Component(m_iLevelIndex, Proto::ZeroZone_Navigation, TEXT("Com_Navigation"), m_pNavigationCom)))
            return E_FAIL;
    }
    else if (m_iLevelIndex == ETOUI(LEVEL::LAB_1))
    {

        if (FAILED(__super::Add_Component(m_iLevelIndex, Proto::Lab1_Navigation, TEXT("Com_Navigation"), m_pNavigationCom)))
            return E_FAIL;
    }

    if (FAILED(__super::Add_Component(ETOUI(m_iLevelIndex), Proto::Model_SandBag,
        TEXT("Com_Model"), m_pModelCom)))
        return E_FAIL;

    m_pModelCom->PlayAnimation(0.f);

    if (FAILED(__super::Add_Component(ETOUI(LEVEL::STATIC), Proto::Cube_Collider, TEXT("Com_Cube_Collider"), m_pCube_Collider)))
        return E_FAIL;

    const BoundingBox& AABB = m_pModelCom->GetBoundingBox();
    m_pCube_Collider->Set_OBBSize(AABB);
    m_pCube_Collider->Set_Offset({ 0.f, AABB.Center.y, 0.f });
    m_pCube_Collider->Set_IsTrigger(false);
    m_pCube_Collider->Update_Info();

    if (FAILED(__super::Add_Component(ETOUI(LEVEL::STATIC), Proto::VS_ANIM_MODEL,
        TEXT("Com_VS"), m_pVSCom)))
        return E_FAIL;
    if (FAILED(__super::Add_Component(ETOUI(LEVEL::STATIC), Proto::VS_ANIM_MODEL_OUTLINE,
        TEXT("Com_VSTouched"), m_pVSTouchedCom)))
        return E_FAIL;

    if (FAILED(__super::Add_Component(ETOUI(LEVEL::STATIC), Proto::PS_MODEL,
        TEXT("Com_PS"), m_pPSCom)))
        return E_FAIL;

    if (FAILED(__super::Add_Component(ETOUI(LEVEL::STATIC), Proto::PS_MODEL_SANDBAG,
        TEXT("Com_PSTouched"), m_pPSTouchedCom)))
        return E_FAIL;

    return S_OK;
}

HRESULT CSandBag::Ready_ConstantBuffer()
{
    XMMATRIX matNoTrans = XMLoadFloat4x4(m_pTransformCom->Get_WorldMatrixPtr());
    XMStoreFloat4x4(&m_tCBData.mat_World, matNoTrans);

    matNoTrans.r[3] = XMVectorSet(0.f, 0.f, 0.f, 1.f);
    XMMATRIX matWorldInvTranspos = XMMatrixTranspose(XMMatrixInverse(nullptr, matNoTrans));
    XMStoreFloat4x4(&m_tCBData.mat_WorldInvTranspose, matWorldInvTranspos);

    m_pCB = CConstantBuffer::Create(m_pDevice, m_pContext, &m_tCBData, sizeof(m_tCBData));
    if (nullptr == m_pCB)
        return E_FAIL;

    return S_OK;
}

void CSandBag::Update_ConstantBuffer()
{
    XMMATRIX matNoTrans = XMLoadFloat4x4(m_pTransformCom->Get_WorldMatrixPtr());
    XMStoreFloat4x4(&m_tCBData.mat_World, matNoTrans);

    matNoTrans.r[3] = XMVectorSet(0.f, 0.f, 0.f, 1.f);
    XMMATRIX matWorldInvTranspos = XMMatrixTranspose(XMMatrixInverse(nullptr, matNoTrans));
    XMStoreFloat4x4(&m_tCBData.mat_WorldInvTranspose, matWorldInvTranspos);
}

HRESULT CSandBag::Bind_Shader(shared_ptr<CVertexShader> pVS, shared_ptr<CPixelShader> pPS)
{
    if (FAILED(pVS->Begin()))
        return E_FAIL;

    if (FAILED(pPS->Begin()))
        return E_FAIL;
    return S_OK;
}

HRESULT CSandBag::Bind_ShaderResources(const matrix_t& matWorld)
{
    Update_ConstantBuffer();
    if (FAILED(m_pCB->Bind_Vertex_ShaderResource(0, &m_tCBData)))
        return E_FAIL;

    if (FAILED(m_pCB->Bind_Pixel_ShaderResource(0, &m_tCBData)))
        return E_FAIL;
    return S_OK;
}

HRESULT CSandBag::Render_Mesh(const XMMATRIX& matWorld, shared_ptr<CVertexShader> pVS, shared_ptr<CPixelShader> pPS)
{
    if (FAILED(Bind_ShaderResources(matWorld)))
        return E_FAIL;

    if (FAILED(Bind_Shader(pVS, pPS)))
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

shared_ptr<CSandBag> CSandBag::Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
{
    auto pInstance = shared_ptr<CSandBag>(new CSandBag(pDevice, pContext));

    if (FAILED(pInstance->Initialize_Prototype()))
    {
        MSG_BOX("Create Failed : CSandBag");
        pInstance.reset();
    }
    return pInstance;
}

shared_ptr<CPrototype> CSandBag::Clone(void* pArg)
{
    auto pInstance = shared_ptr<CSandBag>(new CSandBag(*this));

    if (FAILED(pInstance->Initialize(pArg)))
    {
        MSG_BOX("Clone Failed : CSandBag");
        pInstance.reset();
    }
    return pInstance;
}
