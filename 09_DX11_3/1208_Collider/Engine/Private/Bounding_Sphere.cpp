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

#ifdef _DEBUG

HRESULT CBounding_Sphere::Render(shared_ptr<PrimitiveBatch<VertexPositionColor>> pBatch)
{
    DX::Draw(pBatch.get(), *m_pDesc, XMVectorSet(1.f, 1.f, 1.f, 1.f));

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
