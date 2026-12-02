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

	vector_t vDir = {};
	vDir = XMLoadFloat3(&m_vPoints[ETOUI(POINT::B)]) - XMLoadFloat3(&m_vPoints[ETOUI(POINT::A)]);
	m_vNormals[ETOUI(LINE::AB)] = float3_t(XMVectorGetZ(vDir) * -1.f, 0.f, XMVectorGetX(vDir));
	
	vDir = XMLoadFloat3(&m_vPoints[ETOUI(POINT::C)]) - XMLoadFloat3(&m_vPoints[ETOUI(POINT::B)]);
	m_vNormals[ETOUI(LINE::BC)] = float3_t(XMVectorGetZ(vDir) * -1.f, 0.f, XMVectorGetX(vDir));
	
	vDir = XMLoadFloat3(&m_vPoints[ETOUI(POINT::A)]) - XMLoadFloat3(&m_vPoints[ETOUI(POINT::C)]);
	m_vNormals[ETOUI(LINE::CA)] = float3_t(XMVectorGetZ(vDir) * -1.f, 0.f, XMVectorGetX(vDir));

	for (uint32_t i = 0; i < ETOUI(LINE::END); i++)
	{
		XMStoreFloat3(&m_vNormals[i],
			XMVector3Normalize(XMLoadFloat3(&m_vNormals[i])));
	}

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
		MSG_BOX("Failed to Create : CCell");
		pInstance.reset();
	}
	return pInstance;
}
