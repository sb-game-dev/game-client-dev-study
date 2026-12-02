#include "Navigation.h"
#include "Cell.h"
#include "VertexShader.h"
#include "PixelShader.h"
CNavigation::CNavigation(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
	:CComponent{pDevice,pContext}
{
}

HRESULT CNavigation::Initialize_Prototype(const tchar_t* pNavigationDataFilePath)
{
	if (FAILED(__super::Initialize_Prototype()))
		return E_FAIL;

	if (nullptr != pNavigationDataFilePath)
	{
		FILE* pFile = { nullptr };
		_wfopen_s(&pFile, pNavigationDataFilePath, L"rb");

		uint32_t iNumPoints = {};
		fread(&iNumPoints, sizeof(uint32_t), 1, pFile);

		float3_t	vPoints[3] = {};
		for (uint32_t i = 0; i < iNumPoints / 3; ++i)
		{
			fread(&vPoints, sizeof(float3_t), 3, pFile);
			auto pCell = CCell::Create(m_pDevice, m_pContext, vPoints, ETOUI(m_Cells.size()));
			if (nullptr == pCell)
				return E_FAIL;
			m_Cells.push_back(pCell);
		}
		fclose(pFile);
	}

#ifdef _DEBUG
	m_pVS = CVertexShader::Create(m_pDevice, m_pContext, TEXT("../bin/Shader/Cell_VertexShader.hlsl"), VTXCOL::Elements, VTXCOL::iNumElements);
	if (nullptr == m_pVS)
		return E_FAIL;

	m_pPS = CPixelShader::Create(m_pDevice, m_pContext, TEXT("../bin/Shader/Cell_PixelShader.hlsl"));
	if (nullptr == m_pPS)
		return E_FAIL;

#endif

	return S_OK;
}

HRESULT CNavigation::Initialize(void* pArg)
{
	if (FAILED(__super::Initialize(pArg)))
		return E_FAIL;
	return S_OK;
}

#ifdef _DEBUG
void CNavigation::Add_Cell(float3_t* vPoints)
{
	auto pCell = CCell::Create(m_pDevice, m_pContext, vPoints, ETOUI(m_Cells.size()));
	if (nullptr == pCell)
		return;
	m_Cells.push_back(pCell);
}

HRESULT CNavigation::Render()
{
	m_pVS->Begin();
	m_pPS->Begin();

	for (const auto& pCell : m_Cells)
	{
		if (nullptr != pCell)
			pCell->Render();
	}
	return S_OK;
}
#endif

shared_ptr<CNavigation> CNavigation::Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext, const tchar_t* pNavigationDataFilePath)
{
	auto pInstance = shared_ptr<CNavigation>(new CNavigation(pDevice, pContext));
	if (FAILED(pInstance->Initialize_Prototype(pNavigationDataFilePath)))
	{
		MSG_BOX("Create Failed : CNavigation");
		pInstance.reset();
	}
	return pInstance;
}

shared_ptr<CPrototype> CNavigation::Clone(void* pArg)
{
	auto pInstance = shared_ptr<CNavigation>(new CNavigation(*this));
	if (FAILED(pInstance->Initialize(pArg)))
	{
		MSG_BOX("Clone Failed : CNavigation");
		pInstance.reset();
	}
	return pInstance;
}


