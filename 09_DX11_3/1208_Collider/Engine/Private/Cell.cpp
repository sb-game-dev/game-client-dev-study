#include "Cell.h"
#include "GameInstance.h"

CCell::CCell(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
	: m_pDevice { pDevice }
	, m_pContext { pContext }
{
}

vector_t CCell::Get_Center() const
{
    vector_t		vCenter = {};

    for (uint32_t i = 0; i < 3; i++)
        vCenter += XMLoadFloat3(&m_vPoints[i]);

    return XMVectorSetW(vCenter / 3.f, 1.f);    
}

HRESULT CCell::Initialize(const float3_t* pPoints, uint32_t iIndex)
{
    m_iIndex = iIndex;

    memcpy(m_vPoints, pPoints, sizeof float3_t * POINT::P_END);

    vector_t        vDir = {};
    vDir = XMLoadFloat3(&m_vPoints[POINT::B]) - XMLoadFloat3(&m_vPoints[POINT::A]);
    m_vNormals[LINE::AB] = float3_t(XMVectorGetZ(vDir) * -1.f, 0.f, XMVectorGetX(vDir));

    vDir = XMLoadFloat3(&m_vPoints[POINT::C]) - XMLoadFloat3(&m_vPoints[POINT::B]);
    m_vNormals[LINE::BC] = float3_t(XMVectorGetZ(vDir) * -1.f, 0.f, XMVectorGetX(vDir));

    vDir = XMLoadFloat3(&m_vPoints[POINT::A]) - XMLoadFloat3(&m_vPoints[POINT::C]);
    m_vNormals[LINE::CA] = float3_t(XMVectorGetZ(vDir) * -1.f, 0.f, XMVectorGetX(vDir));

    for (uint32_t i = 0; i < LINE::L_END; i++)
    {
        XMStoreFloat3(&m_vNormals[i], 
            XMVector3Normalize(XMLoadFloat3(&m_vNormals[i])));
    }

    XMStoreFloat4(&m_vPlane, XMPlaneFromPoints(
        XMLoadFloat3(&m_vPoints[POINT::A]),
        XMLoadFloat3(&m_vPoints[POINT::B]),
        XMLoadFloat3(&m_vPoints[POINT::C])));

#ifdef _DEBUG
    m_pVIBuffer = CVIBuffer_Cell::Create(m_pDevice, m_pContext, m_vPoints);
    if (nullptr == m_pVIBuffer)
        return E_FAIL;
#endif

	return S_OK;
}

bool_t CCell::isIn(fvector_t vResultPos, int32_t* pNeighborIndex)
{
    for (uint32_t i = 0; i < LINE::L_END; ++i)    
    {
        vector_t    vRedDir = XMVector3Normalize(vResultPos - XMLoadFloat3(&m_vPoints[i]));

        if (0 < XMVectorGetX(XMVector3Dot(vRedDir, XMLoadFloat3(&m_vNormals[i]))))
        {
            *pNeighborIndex = m_iNeighborIndices[i];
            return false;
        }
    }

    return true;
}

bool_t CCell::Compare_Points(fvector_t vSourPoint, fvector_t vDestPoint)
{
    if (true == XMVector3Equal(vSourPoint, XMLoadFloat3(&m_vPoints[POINT::A])))
    {
        if (true == XMVector3Equal(vDestPoint, XMLoadFloat3(&m_vPoints[POINT::B])))
            return true;
        if (true == XMVector3Equal(vDestPoint, XMLoadFloat3(&m_vPoints[POINT::C])))
            return true;       
    }

    if (true == XMVector3Equal(vSourPoint, XMLoadFloat3(&m_vPoints[POINT::B])))
    {
        if (true == XMVector3Equal(vDestPoint, XMLoadFloat3(&m_vPoints[POINT::C])))
            return true;
        if (true == XMVector3Equal(vDestPoint, XMLoadFloat3(&m_vPoints[POINT::A])))
            return true;
    }

    if (true == XMVector3Equal(vSourPoint, XMLoadFloat3(&m_vPoints[POINT::C])))
    {
        if (true == XMVector3Equal(vDestPoint, XMLoadFloat3(&m_vPoints[POINT::A])))
            return true;
        if (true == XMVector3Equal(vDestPoint, XMLoadFloat3(&m_vPoints[POINT::B])))
            return true;
    }

    return false;
}

f32_t CCell::Compute_Height(fvector_t vPosition)
{
    // y = (-ax -cz -d) / b

    return (-m_vPlane.x * vPosition.m128_f32[0] - m_vPlane.z * vPosition.m128_f32[2] - m_vPlane.w)  / m_vPlane.y;
}

#ifdef _DEBUG

HRESULT CCell::Render()
{

    m_pVIBuffer->Bind_Resources();

    m_pVIBuffer->Render();

    return S_OK;
}

#endif

shared_ptr<CCell> CCell::Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext, const float3_t* pPoints, uint32_t iIndex)
{
    auto pInstance = shared_ptr<CCell>(new CCell(pDevice, pContext));

    if (FAILED(pInstance->Initialize(pPoints, iIndex)))
    {
        MSG_BOX("Failed to Created : CCell");
        pInstance.reset();
    }

    return pInstance;
}
