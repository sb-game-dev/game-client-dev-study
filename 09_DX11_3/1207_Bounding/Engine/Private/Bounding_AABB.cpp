#include "Bounding_AABB.h"

CBounding_AABB::CBounding_AABB(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
	: CBounding { pDevice, pContext }
{
}

HRESULT CBounding_AABB::Initialize(CBounding::BOUNDING_DESC* pArg)
{
    auto        pDesc = static_cast<AABB_DESC*>(pArg);

    m_pOriginalDesc = make_shared<BoundingBox>(pDesc->vCenter, pDesc->vExtents);
    m_pDesc = make_shared<BoundingBox>(*m_pOriginalDesc);

	return S_OK;
}

void CBounding_AABB::Update(fmatrix_t WorldMatrix)
{
    m_pOriginalDesc->Transform(*m_pDesc, WorldMatrix);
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
