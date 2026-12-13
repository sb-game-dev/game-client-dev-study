#include "Cell.h"
#include "VIBuffer_Cell.h"

CCell::CCell(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
	: m_pDevice{ pDevice }
	, m_pContext{ pContext }
{
}

HRESULT CCell::Initialize(const float3_t* pPoints, uint32_t iIndex)
{
	memcpy(m_vPoints, pPoints, sizeof(float3_t) * ETOUI(POINT::END));
	m_iIndex = iIndex;

	vector_t vDirAB = XMLoadFloat3(&m_vPoints[ETOUI(POINT::B)]) - XMLoadFloat3(&m_vPoints[ETOUI(POINT::A)]);
	vector_t vDirBC = XMLoadFloat3(&m_vPoints[ETOUI(POINT::C)]) - XMLoadFloat3(&m_vPoints[ETOUI(POINT::B)]);

	if (XMVectorGetY(XMVector3Cross(vDirAB, vDirBC)) < 0.f)
	{
		float3_t vTemp = m_vPoints[ETOUI(POINT::B)];
		m_vPoints[ETOUI(POINT::B)] = m_vPoints[ETOUI(POINT::C)];
		m_vPoints[ETOUI(POINT::C)] = vTemp;
	}
	vDirAB = XMLoadFloat3(&m_vPoints[ETOUI(POINT::B)]) - XMLoadFloat3(&m_vPoints[ETOUI(POINT::A)]);
	vDirBC = XMLoadFloat3(&m_vPoints[ETOUI(POINT::C)]) - XMLoadFloat3(&m_vPoints[ETOUI(POINT::B)]);
	vector_t vDirCA = XMLoadFloat3(&m_vPoints[ETOUI(POINT::A)]) - XMLoadFloat3(&m_vPoints[ETOUI(POINT::C)]);

	m_vNormals[ETOUI(LINE::AB)] = float3_t(XMVectorGetZ(vDirAB) * -1.f, 0.f, XMVectorGetX(vDirAB));
	m_vNormals[ETOUI(LINE::BC)] = float3_t(XMVectorGetZ(vDirBC) * -1.f, 0.f, XMVectorGetX(vDirBC));
	m_vNormals[ETOUI(LINE::CA)] = float3_t(XMVectorGetZ(vDirCA) * -1.f, 0.f, XMVectorGetX(vDirCA));

	XMStoreFloat4(&m_vPlane ,XMPlaneFromPoints(
		XMLoadFloat3(&m_vPoints[ETOUI(POINT::A)]), 
		XMLoadFloat3(&m_vPoints[ETOUI(POINT::B)]),
		XMLoadFloat3(&m_vPoints[ETOUI(POINT::C)])
	));

#ifdef _DEBUG
	m_pVIBuffer = CVIBuffer_Cell::Create(m_pDevice, m_pContext, m_vPoints, float4_t(1.f, 0.f, 0.f, 1.f));
	if (nullptr == m_pVIBuffer)
		return E_FAIL;
#endif

	return S_OK;
}

#ifdef _DEBUG
HRESULT CCell::Render()
{
	if (true == Is_Active)
	{
		m_pVIBuffer->Bind_Resources();

		m_pVIBuffer->Render();
	}
	return S_OK;
}
vector_t CCell::Get_Center() const
{
	vector_t vCenter = (XMLoadFloat3(&m_vPoints[0]) + XMLoadFloat3(&m_vPoints[1]) + XMLoadFloat3(&m_vPoints[2])) / 3.f;
	return XMVectorSetW(vCenter, 1.f);
}
#endif
vector_t CCell::Get_SlideDir(fvector_t vResultPos, fvector_t vDir)
{
	for (uint32_t i = 0; i < 3; ++i)
	{
		vector_t vResult = vResultPos - XMLoadFloat3(&m_vPoints[i]);
		if (0 < XMVectorGetX(XMVector3Dot(vResult, XMLoadFloat3(&m_vNormals[i]))))
		{
			vector_t vNormDir = XMVector3Normalize(vDir);
			vector_t vNormNormal = XMVector3Normalize(XMLoadFloat3(&m_vNormals[i]));
			
			f32_t fDot = XMVectorGetX(XMVector3Dot(vNormNormal, vNormDir));

			return vNormDir + vNormNormal * -fDot;
		}
	}
	return vector_t();
}
bool_t CCell::isIn(fvector_t vResultPos, int32_t* pNeighborIndex)
{
	if (false == Is_Active)
	{
		*pNeighborIndex = -1;
		return false;
	}

	for (uint32_t i = 0; i < ETOUI(LINE::END); ++i)
	{
		vector_t vResult = vResultPos - XMLoadFloat3(&m_vPoints[i]);
		if (0 < XMVectorGetX(XMVector3Dot(vResult, XMLoadFloat3(&m_vNormals[i]))))
		{
			*pNeighborIndex = m_iNeighborIndices[i]; 
			return false;
		}
	}
	return true;
}
bool_t CCell::isInWithoutActive(fvector_t vResultPos, int32_t* pNeighborIndex)
{
	for (uint32_t i = 0; i < ETOUI(LINE::END); ++i)
	{
		vector_t vResult = vResultPos - XMLoadFloat3(&m_vPoints[i]);
		if (0 < XMVectorGetX(XMVector3Dot(vResult, XMLoadFloat3(&m_vNormals[i]))))
		{
			*pNeighborIndex = m_iNeighborIndices[i];
			return false;
		}
	}
	return true;
}
bool_t CCell::Compare_Points(fvector_t vSourcePoint, fvector_t vDestPoint)
{
	if (true == XMVector3Equal(vSourcePoint, XMLoadFloat3(&m_vPoints[ETOUI(POINT::A)])))
	{
		if (true == XMVector3Equal(vDestPoint, XMLoadFloat3(&m_vPoints[ETOUI(POINT::B)])))
			return true;
		if (true == XMVector3Equal(vDestPoint, XMLoadFloat3(&m_vPoints[ETOUI(POINT::C)])))
			return true;
	}

	if (true == XMVector3Equal(vSourcePoint, XMLoadFloat3(&m_vPoints[ETOUI(POINT::B)])))
	{
		if (true == XMVector3Equal(vDestPoint, XMLoadFloat3(&m_vPoints[ETOUI(POINT::C)])))
			return true;
		if (true == XMVector3Equal(vDestPoint, XMLoadFloat3(&m_vPoints[ETOUI(POINT::A)])))
			return true;
	}

	if (true == XMVector3Equal(vSourcePoint, XMLoadFloat3(&m_vPoints[ETOUI(POINT::C)])))
	{
		if (true == XMVector3Equal(vDestPoint, XMLoadFloat3(&m_vPoints[ETOUI(POINT::A)])))
			return true;
		if (true == XMVector3Equal(vDestPoint, XMLoadFloat3(&m_vPoints[ETOUI(POINT::B)])))
			return true;
	}

	return false;
}

f32_t CCell::Compute_Height(fvector_t vPosition)
{
	float3_t vPos = {};
	XMStoreFloat3(&vPos, vPosition);
	return (m_vPlane.x * vPos.x + m_vPlane.z * vPos.z + m_vPlane.w) / -m_vPlane.y;
}

void CCell::Add_DeActiveCnt()
{ 
	++m_iDeActiveCnt;
	Is_Active = false;
}

void CCell::Subtract_DeActiveCnt()
{
	if (m_iDeActiveCnt <= 0)
		return;

	--m_iDeActiveCnt;
	if (m_iDeActiveCnt == 0)
		Is_Active = true;
}


shared_ptr<CCell> CCell::Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext, const float3_t* pPoints, uint32_t iIndex)
{
	auto pInstance = shared_ptr<CCell>(new CCell(pDevice, pContext));
	if (FAILED(pInstance->Initialize(pPoints, iIndex)))
	{
		MSG_BOX("Failed to Create : CCell");
		pInstance.reset();
	}
	return pInstance;
}
