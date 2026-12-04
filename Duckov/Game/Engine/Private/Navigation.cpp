#include "Navigation.h"
#include "Cell.h"
#include "VertexShader.h"
#include "PixelShader.h"
#include "Transform.h"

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

		uint32_t iNumMesh = {};
		fread(&iNumMesh, sizeof(uint32_t), 1, pFile);

		for (uint32_t i = 0; i < iNumMesh; ++i)
		{
			float3_t	vPoints[3] = {};
			fread(vPoints, sizeof(float3_t), 3, pFile);
			auto pCell = CCell::Create(m_pDevice, m_pContext, vPoints, ETOUI(m_Cells.size()));
			if (nullptr == pCell)
				return E_FAIL;
			for (uint32_t i = 0; i < 3; ++i)
			{
				int32_t iNeighborIndex = { -1 };
				fread(&iNeighborIndex, sizeof(int32_t), 1, pFile);
				pCell->Set_NeighborIndex(CCell::LINE(i), iNeighborIndex);
			}
			m_Cells.push_back(pCell);
		}
		fclose(pFile);
	}

	//if (FAILED(SetUp_Neighbors()))
	//	return E_FAIL;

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

	if (nullptr != pArg)
	{
		auto Desc = static_cast<NAVIGATION_DESC*>(pArg);

		vector_t vPos = Desc->pParentTransform->Get_State(STATE::POSITION);
		for (const auto& Cell : m_Cells)
		{
			if (Cell->isIn(vPos, &m_iCurrentCellIndex))
			{
				return S_OK;
			}
		}
	}
	return S_OK;
}

#ifdef _DEBUG
void CNavigation::Add_Cell(float3_t* vPoints)
{
	auto pNewCell = CCell::Create(m_pDevice, m_pContext, vPoints, ETOUI(m_Cells.size()));
	if (nullptr == pNewCell)
		return;

	vector_t vNewA = pNewCell->Get_Point(CCell::POINT::A);
	vector_t vNewB = pNewCell->Get_Point(CCell::POINT::B);
	vector_t vNewC = pNewCell->Get_Point(CCell::POINT::C);

	for (auto& pSourCell : m_Cells)
	{
		vector_t vSrcA = pSourCell->Get_Point(CCell::POINT::A);
		vector_t vSrcB = pSourCell->Get_Point(CCell::POINT::B);
		vector_t vSrcC = pSourCell->Get_Point(CCell::POINT::C);

		if (true == pNewCell->Compare_Points(vSrcA, vSrcB))
		{
			pSourCell->Set_NeighborIndex(CCell::LINE::AB, pNewCell->Get_Index());

			if (pSourCell->Compare_Points(vNewA, vNewB)) pNewCell->Set_NeighborIndex(CCell::LINE::AB, pSourCell->Get_Index());
			if (pSourCell->Compare_Points(vNewB, vNewC)) pNewCell->Set_NeighborIndex(CCell::LINE::BC, pSourCell->Get_Index());
			if (pSourCell->Compare_Points(vNewC, vNewA)) pNewCell->Set_NeighborIndex(CCell::LINE::CA, pSourCell->Get_Index());
		}

		if (true == pNewCell->Compare_Points(vSrcB, vSrcC))
		{
			pSourCell->Set_NeighborIndex(CCell::LINE::BC, pNewCell->Get_Index());

			if (pSourCell->Compare_Points(vNewA, vNewB)) pNewCell->Set_NeighborIndex(CCell::LINE::AB, pSourCell->Get_Index());
			if (pSourCell->Compare_Points(vNewB, vNewC)) pNewCell->Set_NeighborIndex(CCell::LINE::BC, pSourCell->Get_Index());
			if (pSourCell->Compare_Points(vNewC, vNewA)) pNewCell->Set_NeighborIndex(CCell::LINE::CA, pSourCell->Get_Index());
		}

		if (true == pNewCell->Compare_Points(vSrcC, vSrcA))
		{
			pSourCell->Set_NeighborIndex(CCell::LINE::CA, pNewCell->Get_Index());

			if (pSourCell->Compare_Points(vNewA, vNewB)) pNewCell->Set_NeighborIndex(CCell::LINE::AB, pSourCell->Get_Index());
			if (pSourCell->Compare_Points(vNewB, vNewC)) pNewCell->Set_NeighborIndex(CCell::LINE::BC, pSourCell->Get_Index());
			if (pSourCell->Compare_Points(vNewC, vNewA)) pNewCell->Set_NeighborIndex(CCell::LINE::CA, pSourCell->Get_Index());
		}
	}
	m_Cells.push_back(pNewCell);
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



bool_t CNavigation::Can_Move(fvector_t vResultPos)
{
	if (-1 == m_iCurrentCellIndex)
		return false;

	int32_t iNeighborIndex = { -1 };
	// 움직인 결과 위치(vResultPos)가 셀 안에 있다면
	if (true == m_Cells[m_iCurrentCellIndex]->isIn(vResultPos, &iNeighborIndex))
		return true;
	// 움직인 결과 위치(vResultPos)가 셀 밖에 있다면
	else
	{
		// 나간 쪽에 이웃이 있어서 iNeighborIndex가 -1이 아니게 되었다면 m_iCurrentIndex 갱신
		if (-1 != iNeighborIndex)
		{
			// 나간쪽에 이웃이 있긴한데 정확한 이웃이 아니라면 계속 탐색
			while (false == m_Cells[iNeighborIndex]->isIn(vResultPos, &iNeighborIndex))
			{
				// 탐색결과 못가는 경우였다면 이동못하게 설정
				if (-1 == iNeighborIndex)
					return false;
			}
			m_iCurrentCellIndex = iNeighborIndex;
		}
		else
			return false;
	}
	return true;
}

vector_t CNavigation::On_Navigation(fvector_t vPosition)
{
	return XMVectorSetY(vPosition, m_Cells[m_iCurrentCellIndex]->Compute_Height(vPosition));
}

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


