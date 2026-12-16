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
      //   m_isCollision = m_pDesc->Intersects(*static_pointer_cast<CBounding_OBB>(pTarget)->Get_Desc().get());
        m_isCollision = Intersect_OBB(static_pointer_cast<CBounding_OBB>(pTarget));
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

bool_t CBounding_OBB::Intersect_OBB(shared_ptr<CBounding_OBB> pTarget)
{
    tagOBBDesc      OBBDesc[2] = {
        Compute_OBBDesc(), 
        pTarget->Compute_OBBDesc()
    };

    f32_t           fDistance[3] = {};

    for (uint32_t i = 0; i < 2; i++)
    {
        for (uint32_t j = 0; j < 3; j++)
        {
            fDistance[0] = fabs(XMVectorGetX(XMVector3Dot(
                XMLoadFloat3(&OBBDesc[1].vCenter) - XMLoadFloat3(&OBBDesc[0].vCenter),
                XMLoadFloat3(&OBBDesc[i].vAlignDir[j])
            )));

            fDistance[1] =
                fabs(XMVectorGetX(XMVector3Dot(
                    XMLoadFloat3(&OBBDesc[0].vCenterDir[0]),
                    XMLoadFloat3(&OBBDesc[i].vAlignDir[j])))) +
                fabs(XMVectorGetX(XMVector3Dot(
                    XMLoadFloat3(&OBBDesc[0].vCenterDir[1]),
                    XMLoadFloat3(&OBBDesc[i].vAlignDir[j])))) +
                fabs(XMVectorGetX(XMVector3Dot(
                    XMLoadFloat3(&OBBDesc[0].vCenterDir[2]),
                    XMLoadFloat3(&OBBDesc[i].vAlignDir[j]))));

            fDistance[2] =
                fabs(XMVectorGetX(XMVector3Dot(
                    XMLoadFloat3(&OBBDesc[1].vCenterDir[0]),
                    XMLoadFloat3(&OBBDesc[i].vAlignDir[j])))) +
                fabs(XMVectorGetX(XMVector3Dot(
                    XMLoadFloat3(&OBBDesc[1].vCenterDir[1]),
                    XMLoadFloat3(&OBBDesc[i].vAlignDir[j])))) +
                fabs(XMVectorGetX(XMVector3Dot(
                    XMLoadFloat3(&OBBDesc[1].vCenterDir[2]),
                    XMLoadFloat3(&OBBDesc[i].vAlignDir[j]))));

            if (fDistance[0] > fDistance[1] + fDistance[2])
                return false;
        }
    } 

    return true;
}

CBounding_OBB::tagOBBDesc CBounding_OBB::Compute_OBBDesc()
{
    tagOBBDesc      OBBDesc{};

    OBBDesc.vCenter = m_pDesc->Center;

    float3_t        vPoints[8] = {};
    m_pDesc->GetCorners(vPoints);

    XMStoreFloat3(&OBBDesc.vCenterDir[0], 
        (XMLoadFloat3(&vPoints[5]) - XMLoadFloat3(&vPoints[4])) * 0.5f);
    XMStoreFloat3(&OBBDesc.vCenterDir[1],
        (XMLoadFloat3(&vPoints[7]) - XMLoadFloat3(&vPoints[4])) * 0.5f);
    XMStoreFloat3(&OBBDesc.vCenterDir[2],
        (XMLoadFloat3(&vPoints[0]) - XMLoadFloat3(&vPoints[4])) * 0.5f);

    for (uint32_t i = 0; i < 3; i++)
        XMStoreFloat3(&OBBDesc.vAlignDir[i],
            XMVector3Normalize(XMLoadFloat3(&OBBDesc.vCenterDir[i])));

    return OBBDesc;
}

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
