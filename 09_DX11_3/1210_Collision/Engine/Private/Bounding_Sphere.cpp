#include "Bounding_AABB.h"
#include "Bounding_OBB.h"
#include "Bounding_Sphere.h"


#include "DebugDraw.h"

CBounding_Sphere::CBounding_Sphere(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
	: CBounding { pDevice, pContext }
{
}

HRESULT CBounding_Sphere::Initialize(CBounding::BOUNDING_DESC* pArg)
{
    auto        pDesc = static_cast<SPHERE_DESC*>(pArg);

    m_pOriginalDesc = make_shared<BoundingSphere>(pDesc->vCenter, pDesc->fRadius);
    m_pDesc = make_shared<BoundingSphere>(*m_pOriginalDesc);

	return S_OK;
}

void CBounding_Sphere::Update(fmatrix_t WorldMatrix)
{
  
    m_pOriginalDesc->Transform(*m_pDesc, WorldMatrix);
}
bool_t CBounding_Sphere::Intersect(COLLIDER eType, shared_ptr<CBounding> pTarget)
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

HRESULT CBounding_Sphere::Render(shared_ptr<PrimitiveBatch<VertexPositionColor>> pBatch)
{
    DX::Draw(pBatch.get(), *m_pDesc, true == m_isCollision ? XMVectorSet(1.f, 0.f, 0.f, 1.f) : XMVectorSet(0.f, 1.f, 0.f, 1.f));

    return S_OK;
}

#endif

shared_ptr<CBounding_Sphere> CBounding_Sphere::Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext, CBounding::BOUNDING_DESC* pArg)
{
    auto pInstance = shared_ptr<CBounding_Sphere>(new CBounding_Sphere(pDevice, pContext));

    if (FAILED(pInstance->Initialize(pArg)))
    {
        MSG_BOX("Failed to Created : CBounding_Sphere");
        pInstance.reset();
    }

    return pInstance;
}
