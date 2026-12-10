#include "Monster.h"

#include "GameInstance.h"

CMonster::CMonster(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
    : CGameObject { pDevice, pContext }
{
}

HRESULT CMonster::Initialize_Prototype()
{
    if (FAILED(__super::Initialize_Prototype()))
        return E_FAIL;

    /* 백그라운드 원형객체에 필요한 정보를 다 채워둔다. */
    


    return S_OK;
}

HRESULT CMonster::Initialize(void* pArg)
{
    /* 백그라운드 사본객체를 생성할때 원형이 읽어놓은 정보를 사본객체에게 채워준다. */   
    if (FAILED(__super::Initialize(pArg)))
        return E_FAIL;

    if (FAILED(Ready_Components()))
       return E_FAIL;

    m_pModelCom->Set_Animation(/*rand() % 20*/0, true);

    return S_OK;
}

void CMonster::Priority_Update(f32_t fTimeDelta)
{
    __super::Priority_Update(fTimeDelta);
}

void CMonster::Update(f32_t fTimeDelta)
{
    __super::Update(fTimeDelta);




    m_pTransformCom->Set_State(::STATE::POSITION, 
        m_pNavigationCom->SetUp_OnNavigation(m_pTransformCom->Get_State(::STATE::POSITION)));

   /* if (true == m_pModelCom->isFinished())
        m_pModelCom->Set_Animation(0, false);*/

    m_pModelCom->Play_Animation(fTimeDelta);

    for (auto& pColliderCom : m_pColliderCom)
        pColliderCom->Update(XMLoadFloat4x4(m_pTransformCom->Get_WorldMatrixPtr()));

    Intersect_ToPlayer();
}

void CMonster::Late_Update(f32_t fTimeDelta)
{
    __super::Late_Update(fTimeDelta);


    /* 백그라운드가 화면에 그려져야하는 상황이라면 렌더러추가해준다. */
    CGameInstance::Get().Add_RenderGroup(RENDERGROUP::NONBLEND, dynamic_pointer_cast<CGameObject>(shared_from_this()));

}

HRESULT CMonster::Render()
{
    if (FAILED(Begin_Draw()))
        return E_FAIL;

    uint32_t        iNumMeshes = m_pModelCom->Get_NumMeshes();

    for (uint32_t i = 0; i < iNumMeshes; i++)
    {
        if (FAILED(m_pModelCom->Bind_BoneMatrices(i, 2)))
            return E_FAIL;

        if (FAILED(m_pModelCom->Bind_Material(i, aiTextureType_DIFFUSE, 0, 0)))
            return E_FAIL;

        if (FAILED(m_pModelCom->Render(i)))
            return E_FAIL;
    }

    if (FAILED(End_Draw()))
        return E_FAIL;

#ifdef _DEBUG
    for (auto& pColliderCom : m_pColliderCom)    
        pColliderCom->Render();   
#endif
   
    return S_OK;
}

HRESULT CMonster::Ready_Components()
{

    if (FAILED(__super::Add_Component(ETOUI(LEVEL::GAMEPLAY), TEXT("Prototype_Component_Model_Fiona"),
        TEXT("Com_Model"), m_pModelCom)))
        return E_FAIL;

    if (FAILED(__super::Add_Component(ETOUI(LEVEL::GAMEPLAY), TEXT("Prototype_Component_VS_AnimMesh"),
        TEXT("Com_VS"), m_pVSCom)))
        return E_FAIL;

    if (FAILED(__super::Add_Component(ETOUI(LEVEL::GAMEPLAY), TEXT("Prototype_Component_PS_Mesh"),
        TEXT("Com_PS"), m_pPSCom)))
        return E_FAIL;

    CNavigation::NAVIGATION_DESC            NavigationDesc{
    .iStartCellIndex = uint32_t(rand() % 15 + 128 * (rand() % 15)),
    .pParentTransform = m_pTransformCom
    };

    if (FAILED(__super::Add_Component(ETOUI(LEVEL::GAMEPLAY), TEXT("Prototype_Component_Navigation_Terrain"),
        TEXT("Com_Navigation"), m_pNavigationCom, &NavigationDesc)))
        return E_FAIL;

    CBounding_AABB::AABB_DESC       AABBDesc{};
    AABBDesc.vSize = float3_t(0.7f, 1.3f, 0.7f);
    AABBDesc.vCenter = float3_t(0.f, AABBDesc.vSize.y * 0.5f, 0.f);
    if (FAILED(__super::Add_Component(ETOUI(LEVEL::GAMEPLAY), TEXT("Prototype_Component_Collider_AABB"),
        TEXT("Com_Collider_AABB"), m_pColliderCom[ETOUI(COLLIDER::AABB)], &AABBDesc)))
        return E_FAIL;

    CBounding_Sphere::SPHERE_DESC       SphereDesc{};
    SphereDesc.fRadius = 0.4f;
    SphereDesc.vCenter = float3_t(0.f, SphereDesc.fRadius, 0.f);

    if (FAILED(__super::Add_Component(ETOUI(LEVEL::GAMEPLAY), TEXT("Prototype_Component_Collider_Sphere"),
        TEXT("Com_Collider_Sphere"), m_pColliderCom[ETOUI(COLLIDER::SPHERE)], &SphereDesc)))
        return E_FAIL;

    CBounding_OBB::OBB_DESC       OBBDesc{};
    OBBDesc.vSize = float3_t(0.7f, 0.7f, 0.7f);
    OBBDesc.vCenter = float3_t(0.f, OBBDesc.vSize.y * 0.5f, 0.f);
    OBBDesc.vRotation = float3_t(0.f, 45.f, 0.f);

    if (FAILED(__super::Add_Component(ETOUI(LEVEL::GAMEPLAY), TEXT("Prototype_Component_Collider_OBB"),
        TEXT("Com_Collider_OBB"), m_pColliderCom[ETOUI(COLLIDER::OBB)], &OBBDesc)))
        return E_FAIL;

    return S_OK;
}

HRESULT CMonster::Bind_Shader()
{
    if (FAILED(m_pVSCom->Begin()))
        return E_FAIL;

    if (FAILED(m_pPSCom->Begin()))
        return E_FAIL;

    return S_OK;
}

HRESULT CMonster::Bind_ShaderResources()
{
    if (FAILED(m_pTransformCom->Bind_Vertex_ShaderResource(ETOUI(VSLOT::WORLD))))
        return E_FAIL;

    return S_OK;
}

HRESULT CMonster::Begin_Draw()
{
    if (FAILED(Bind_Shader()))
        return E_FAIL;

    if (FAILED(Bind_ShaderResources()))
        return E_FAIL;

    if (FAILED(CGameInstance::Get().Bind_BlendState(g_strBS_AlphaBlend)))
        return E_FAIL;


    return S_OK;
}

HRESULT CMonster::End_Draw()
{
    if (FAILED(CGameInstance::Get().Bind_BlendState(g_strBS_Default)))
        return E_FAIL;

    return S_OK;
}

void CMonster::Intersect_ToPlayer()
{
    // auto    pTargetCollider = static_pointer_cast<CCollider>(CGameInstance::Get().Get_Component(ETOUI(LEVEL::GAMEPLAY), TEXT("Layer_Player"), TEXT("Com_Collider_AABB")));
    auto    pTargetCollider = static_pointer_cast<CCollider>(CGameInstance::Get().Get_Component(ETOUI(LEVEL::GAMEPLAY), TEXT("Layer_Player"), TEXT("Part_Weapon"), TEXT("Com_Collider_OBB")));
    if (nullptr == pTargetCollider)
        return;

    m_pColliderCom[ETOUI(COLLIDER::SPHERE)]->Intersect(pTargetCollider);
}

shared_ptr<CMonster> CMonster::Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
{
    auto pInstance = shared_ptr<CMonster>(new CMonster(pDevice, pContext));

    if (FAILED(pInstance->Initialize_Prototype()))
    {
        MSG_BOX("Failed to Created : CMonster");
        pInstance.reset();
    }

    return pInstance;
}


shared_ptr<CPrototype> CMonster::Clone(void* pArg)
{
    shared_ptr<CMonster> pInstance = shared_ptr<CMonster>(new CMonster(*this));

    if (FAILED(pInstance->Initialize(pArg)))
    {
        MSG_BOX("Failed to Cloned : CMonster");
        pInstance.reset();
    }

    return pInstance;
}