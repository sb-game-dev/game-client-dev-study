#include "Bounding_AABB.h"
#include "Bounding_OBB.h"
#include "Bounding_Sphere.h"

#include "DebugDraw.h"

CBounding_AABB::CBounding_AABB(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
	: CBounding { pDevice, pContext }
{
}

HRESULT CBounding_AABB::Initialize(CBounding::BOUNDING_DESC* pArg)
{
    auto        pDesc = static_cast<AABB_DESC*>(pArg);

    m_pOriginalDesc = make_shared<BoundingBox>(pDesc->vCenter, float3_t(pDesc->vSize.x * 0.5f, pDesc->vSize.y * 0.5f, pDesc->vSize.z * 0.5f));
    m_pDesc = make_shared<BoundingBox>(*m_pOriginalDesc);

	return S_OK;
}

void CBounding_AABB::Update(fmatrix_t WorldMatrix)
{
    matrix_t        TransformMatrix = WorldMatrix;

    TransformMatrix.r[0] = XMVectorSet(1.f, 0.f, 0.f, 0.f) * XMVector3Length(WorldMatrix.r[0]);
    TransformMatrix.r[1] = XMVectorSet(0.f, 1.f, 0.f, 0.f) * XMVector3Length(WorldMatrix.r[1]);
    TransformMatrix.r[2] = XMVectorSet(0.f, 0.f, 1.f, 0.f) * XMVector3Length(WorldMatrix.r[2]);



    m_pOriginalDesc->Transform(*m_pDesc, TransformMatrix);
}

bool_t CBounding_AABB::Intersect(COLLIDER eType, shared_ptr<CBounding> pTarget)
{
    m_isCollision = false;

    switch (eType)
    {
    case COLLIDER::AABB:
        // m_isCollision = m_pDesc->Intersects(*static_pointer_cast<CBounding_AABB>(pTarget)->Get_Desc().get());
        m_isCollision = Intersect_AABB(static_pointer_cast<CBounding_AABB>(pTarget));
        break;

    case COLLIDER::OBB:
        m_isCollision = m_pDesc->Intersects(*static_pointer_cast<CBounding_OBB>(pTarget)->Get_Desc().get());
        break;

    case COLLIDER::SPHERE:
        m_isCollision = m_pDesc->Intersects(*static_pointer_cast<CBounding_Sphere>(pTarget)->Get_Desc().get());
        break;
    }

    return m_isCollision;
}

#ifdef _DEBUG

HRESULT CBounding_AABB::Render(shared_ptr<PrimitiveBatch<VertexPositionColor>> pBatch)
{
    DX::Draw(pBatch.get(), *m_pDesc, true == m_isCollision ? XMVectorSet(1.f, 0.f, 0.f, 1.f) : XMVectorSet(0.f, 1.f, 0.f, 1.f));

    return S_OK;
}

#endif

bool_t CBounding_AABB::Intersect_AABB(shared_ptr<CBounding_AABB> pTarget)
{
    float3_t        vSourMin = Compute_Min();
    float3_t        vSourMax = Compute_Max();

    float3_t        vDestMin = pTarget->Compute_Min();
    float3_t        vDestMax = pTarget->Compute_Max();

    if (max(vSourMin.x, vDestMin.x) > min(vSourMax.x, vDestMax.x))
        return false;

    if (max(vSourMin.y, vDestMin.y) > min(vSourMax.y, vDestMax.y))
        return false;

    if (max(vSourMin.z, vDestMin.z) > min(vSourMax.z, vDestMax.z))
        return false;


    return true;
}

float3_t CBounding_AABB::Compute_Min()
{
    return float3_t(m_pDesc->Center.x - m_pDesc->Extents.x,
        m_pDesc->Center.y - m_pDesc->Extents.y,
        m_pDesc->Center.z - m_pDesc->Extents.z);    
}

float3_t CBounding_AABB::Compute_Max()
{
    return float3_t(m_pDesc->Center.x + m_pDesc->Extents.x,
        m_pDesc->Center.y + m_pDesc->Extents.y,
        m_pDesc->Center.z + m_pDesc->Extents.z);
}

shared_ptr<CBounding_AABB> CBounding_AABB::Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext, CBounding::BOUNDING_DESC* pArg)
{
    auto pInstance = unique_ptr<CBounding_AABB>(new CBounding_AABB(pDevice, pContext));

    if (FAILED(pInstance->Initialize(pArg)))
    {
        MSG_BOX("Failed to Created : CBounding_AABB");
        pInstance.reset();
    }

    return pInstance;
}
