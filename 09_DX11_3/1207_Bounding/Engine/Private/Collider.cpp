#include "Collider.h"
#include "Bounding_AABB.h"

CCollider::CCollider(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
	: CComponent { pDevice, pContext }
{
}

HRESULT CCollider::Initialize_Prototype(COLLIDER eType)
{
    m_eType = eType;

 
	return S_OK;
}

HRESULT CCollider::Initialize(void* pArg)
{
    auto    pDesc = static_cast<CBounding::BOUNDING_DESC*>(pArg);

    switch (m_eType)
    {
    case COLLIDER::AABB:
        m_pBounding = CBounding_AABB::Create(m_pDevice, m_pContext, pDesc);
        break;
    }
    
	return S_OK;
}

void CCollider::Update(fmatrix_t WorldMatrix)
{
    m_pBounding->Update(WorldMatrix);
}

shared_ptr<CCollider> CCollider::Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext, COLLIDER eType)
{
    auto pInstance = shared_ptr<CCollider>(new CCollider(pDevice, pContext));

    if (FAILED(pInstance->Initialize_Prototype(eType)))
    {
        MSG_BOX("Failed to Created : CCollider");
        pInstance.reset();
    }

    return pInstance;
}


shared_ptr<CPrototype> CCollider::Clone(void* pArg)
{
    auto pInstance = shared_ptr<CCollider>(new CCollider(*this));

    if (FAILED(pInstance->Initialize(pArg)))
    {
        MSG_BOX("Failed to Cloned : CCollider");
        pInstance.reset();
    }

    return pInstance;
}