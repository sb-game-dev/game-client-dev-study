#include "Bounding_AABB.h"
#include "Bounding_OBB.h"
#include "Bounding_Sphere.h"


#include "DebugDraw.h"

CBounding_OBB::CBounding_OBB(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
	: CBounding { pDevice, pContext }
{
}

HRESULT CBounding_OBB::Initialize(CBounding::BOUNDING_DESC* pArg)
{
    auto        pDesc = static_cast<OBB_DESC*>(pArg);

    float4_t    vRotation = {};

    XMStoreFloat4(&vRotation, 
        XMQuaternionRotationRollPitchYaw(XMConvertToRadians(pDesc->vRotation.x), XMConvertToRadians(pDesc->vRotation.y), XMConvertToRadians(pDesc->vRotation.z)));

    m_pOriginalDesc = make_shared<BoundingOrientedBox>(pDesc->vCenter, float3_t(pDesc->vSize.x * 0.5f, pDesc->vSize.y * 0.5f, pDesc->vSize.z * 0.5f), vRotation);
    m_pDesc = make_shared<BoundingOrientedBox>(*m_pOriginalDesc);

	return S_OK;
}

void CBounding_OBB::Update(fmatrix_t WorldMatrix)
{ 

    m_pOriginalDesc->Transform(*m_pDesc, WorldMatrix);
}

bool_t CBounding_OBB::Intersect(COLLIDER eType, shared_ptr<CBounding> pTarget)
{
    m_isCollision = false;

    switch (eType)
    {
    case COLLIDER::AABB:
        m_isCollision = m_pDesc->Intersects(*static_pointer_cast<CBounding_AABB>(pTarget)->Get_Desc().get());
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

HRESULT CBounding_OBB::Render(shared_ptr<PrimitiveBatch<VertexPositionColor>> pBatch)
{
    DX::Draw(pBatch.get(), *m_pDesc, true == m_isCollision ? XMVectorSet(1.f, 0.f, 0.f, 1.f) : XMVectorSet(0.f, 1.f, 0.f, 1.f));

    return S_OK;
}

#endif

shared_ptr<CBounding_OBB> CBounding_OBB::Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext, CBounding::BOUNDING_DESC* pArg)
{
    auto pInstance = shared_ptr<CBounding_OBB>(new CBounding_OBB(pDevice, pContext));

    if (FAILED(pInstance->Initialize(pArg)))
    {
        MSG_BOX("Failed to Created : CBounding_OBB");
        pInstance.reset();
    }

    return pInstance;
}
