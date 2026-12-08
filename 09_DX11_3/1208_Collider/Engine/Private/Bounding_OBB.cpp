#include "Bounding_OBB.h"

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

#ifdef _DEBUG

HRESULT CBounding_OBB::Render(shared_ptr<PrimitiveBatch<VertexPositionColor>> pBatch)
{
    DX::Draw(pBatch.get(), *m_pDesc, XMVectorSet(1.f, 1.f, 1.f, 1.f));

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
