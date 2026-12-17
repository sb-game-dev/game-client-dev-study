#include <queue>
#include "Navigation.h"
#include "Cell.h"
#include "VertexShader.h"
#include "PixelShader.h"
#include "Transform.h"
#include "GameObject.h"

static f32_t Side(const float3_t& a, const float3_t& b, const float3_t& c)
{
	return (c.x - a.x) * (b.z - a.z) - (b.x - a.x) * (c.z - a.z);
}
static bool_t Same(const float3_t& a, const float3_t& b)
{
	return fabsf(a.x - b.x) < 1e-4f && fabsf(a.z - b.z) < 1e-4f;
}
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
			for (uint32_t j = 0; j < 3; ++j)
			{
				int32_t iNeighborIndex = { -1 };
				fread(&iNeighborIndex, sizeof(int32_t), 1, pFile);
				pCell->Set_NeighborIndex(CCell::LINE(j), iNeighborIndex);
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

	m_ParentIndices.resize(m_Cells.size(), -1);
	m_Costs_G.resize(m_Cells.size(), FLT_MAX);
	m_Visited.resize(m_Cells.size(), false);

	return S_OK;
}

void CNavigation::Set_Owner(shared_ptr<class CGameObject> pGameObject)
{ 
	__super::Set_Owner(pGameObject);
	if (nullptr == pGameObject)
		return;
	Reset_CurrentCell(pGameObject->Get_Transform()->Get_State(STATE::POSITION));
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


void CNavigation::Set_CellActive(bool_t bActive, int32_t iCellIndex)
{
	if (0 <= iCellIndex && iCellIndex < ETOI(m_Cells.size()))
		m_Cells[iCellIndex]->SetActive(bActive);
}

void CNavigation::Get_CollisionCellIndices(BoundingOrientedBox& OBB, vector<int32_t>& OutIndices) const
{
	OutIndices.clear();
	BoundingOrientedBox Box = OBB;
	Box.Extents.y += 1.f;
	for (const auto& pCell : m_Cells)
	{
		auto A = pCell->Get_Point(CCell::POINT::A);
		auto B = pCell->Get_Point(CCell::POINT::B);
		auto C = pCell->Get_Point(CCell::POINT::C);

		if (Box.Intersects(A, B, C))
			OutIndices.push_back(ETOUI(pCell->Get_Index()));
	}
}

void CNavigation::Add_DeActiveCnt(int32_t iCellIndex)
{
	m_Cells[iCellIndex]->Add_DeActiveCnt();
}

void CNavigation::Subtract_DeActiveCnt(int32_t iCellIndex)
{
	m_Cells[iCellIndex]->Subtract_DeActiveCnt();
}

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
			int32_t iGuard = 0;
			// 나간쪽에 이웃이 있긴한데 정확한 이웃이 아니라면 계속 탐색
			while (false == m_Cells[iNeighborIndex]->isIn(vResultPos, &iNeighborIndex))
			{
				// 탐색결과 못가는 경우였다면 이동못하게 설정 + 64번 이동해도 못찾으면 순회로 판정
				if (-1 == iNeighborIndex || ++iGuard > 64)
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

bool_t CNavigation::Raycast(fvector_t vStart, fvector_t vEnd, int32_t iStartCell, int32_t iTargetCell) const
{
	const int32_t iNumCells = static_cast<int32_t>(m_Cells.size());

	// 1. 인덱스 유효성 검사
	if (iStartCell < 0 || iStartCell >= iNumCells ||
		iTargetCell < 0 || iTargetCell >= iNumCells)
		return false;

	if (iStartCell == iTargetCell)
		return true;

	// 2. 선분을 XZ 평면 기준으로 준비 (Y는 시작점 높이로 고정)
	vector_t vDir = XMVectorSetY(vEnd - vStart, 0.f);
	f32_t    fLength = XMVectorGetX(XMVector3Length(vDir));

	if (fLength < 1e-4f)	// 거의 같은 위치
		return true;

	// 3. 샘플 개수 계산 (간격 0.2)
	const f32_t   fStep = 0.2f;
	const int32_t iNumSample = static_cast<int32_t>(ceilf(fLength / fStep));

	int32_t iCurIndex = iStartCell;

	// 4. 선분 위의 점을 순서대로 검사
	for (int32_t i = 1; i <= iNumSample; ++i)
	{
		f32_t    fT = static_cast<f32_t>(i) / iNumSample;	// 0 ~ 1
		vector_t vSamplePos = vStart + vDir * fT;

		// 5. 이 점이 들어 있는 셀을 찾을 때까지 이웃으로 넘어간다
		//    (샘플 간격 사이에 얇은 셀이 끼어 있을 수 있어 여러 번 넘어갈 수 있음)
		for (int32_t iIter = 0; iIter < iNumCells; ++iIter)
		{
			int32_t iNeighborIndex = -1;

			// 현재 셀 안에 있으면 다음 샘플로
			if (true == m_Cells[iCurIndex]->isInWithoutActive(vSamplePos, &iNeighborIndex))
				break;

			// 밖으로 나갔는데 그 변에 이웃이 없음 = 벽
			if (-1 == iNeighborIndex)
				return false;

			iCurIndex = iNeighborIndex;
		}

		// 6. 목표 셀에 도착하면 보임
		if (iCurIndex == iTargetCell)
			return true;
	}

	// 7. 끝점까지 벽을 만나지 않았다 -> 보임
	//    (플레이어 셀 인덱스가 한 프레임 늦게 갱신된 경우 등)
	return false;

}

int32_t CNavigation::Find_CellIndex(fvector_t vPosition)
{
	int32_t iTempIndex = { -1 };
	for (const auto& pCell : m_Cells)
	{
		if (true == pCell->isIn(vPosition, &iTempIndex))
			return static_cast<int32_t>(pCell->Get_Index());
	}
	return -1;
}

bool_t CNavigation::Make_Route(int32_t iGoalIndex, fvector_t vStartPos, fvector_t vGoalPos)
{
	// 경로 비우기
	m_Route.clear();

	// 목표 인덱스 설정
	m_iRoutGoalIndex = iGoalIndex;

	// 시작 인덱스 설정
	int32_t iStartIndex = m_iCurrentCellIndex;

	// 셀의 개수 설정
	int32_t iNumCells = static_cast<int32_t>(m_Cells.size());

	//시작인덱스, 목표인덱스 값 유효확인
	if (-1 == iStartIndex || iGoalIndex < 0 || iGoalIndex >= iNumCells)
		return false;

	// 시작점이 목표지점이라면 탐색하지 않고 중점 하나만 넣어서 루트 생성
	if (iStartIndex == iGoalIndex)
	{
		float3_t vGoal = {}; XMStoreFloat3(&vGoal, vGoalPos);
		m_Route.push_back(vGoal);
		return true;
	}

	// 벡터 리셋
	fill(m_ParentIndices.begin(), m_ParentIndices.end(), -1);
	fill(m_Costs_G.begin(), m_Costs_G.end(), FLT_MAX);
	fill(m_Visited.begin(), m_Visited.end(), false);

	// OpenList 설정
	//using NODE = pair<f32_t, int32_t>; //비용, 셀 인덱스

	// priority_queue<T, 컨테이너, 비교>
	// T			: 넣을 데이터
	// vector<T>	: 내부 저장소(거의 항상 vector)
	// 비교			: 어떤 요소를 top에 올릴지 정한다.
	priority_queue<NODE, vector<NODE>, greater<NODE>> OpenList;


	vector<float3_t> EntryPos(m_Cells.size());
	XMStoreFloat3(&EntryPos[iStartIndex], vStartPos);

	m_Costs_G[iStartIndex] = 0.f;
	OpenList.push({ Compute_Distance(iStartIndex,iGoalIndex),iStartIndex });

	int32_t iExpanded = 0;
	while (false == OpenList.empty())
	{
		// priority_queue를 사용하여 가장 작은 셀을 꺼낸다.
		// 우선순위 셀은 값을 넣거나 뺄 때 정렬을 한다.
		// 다만 전체 정렬은 아니고 맨 위가 항상 최솟값이라는 규칙만 즉시 맞춘다.
		int32_t iCurIndex = OpenList.top().iCellIndex;
		OpenList.pop();

		if (true == m_Visited[iCurIndex])
			continue;
		m_Visited[iCurIndex] = true;

		// 탐색에서 실제로 펼친 셀 수가 500개 이상이면 너무 먼 것으로 판단하여 바로 포기
		if (++iExpanded > 500)
			return false;

		// 목표지점을 꺼낼 때 종료한다.
		if (iCurIndex == iGoalIndex)
			break;

		// 이웃 3개 방문 
		for (uint32_t i = 0; i < ETOUI(CCell::LINE::END); ++i)
		{
			int32_t iNeighborIndex = m_Cells[iCurIndex]->Get_NeighborIndex(i);

			// 이웃이 없다 or 이미 방문한 이웃이라면 건너뛰기
			if (-1 == iNeighborIndex || true == m_Visited[iNeighborIndex] || false == m_Cells[iNeighborIndex]->Get_Active())
				continue;

			// 시작점에서 현재 셀까지 걸어온 거리 + 현재 셀과 이웃 셀 한 칸의 거리
			// 이웃 방문 루프 안 (i = 지나는 변 번호)
			vector_t vA = m_Cells[iCurIndex]->Get_Point(CCell::POINT(i));
			vector_t vB = m_Cells[iCurIndex]->Get_Point(CCell::POINT((i + 1) % 3));
			vector_t vMid = (vA + vB) * 0.5f;

			f32_t fCost_NewG = m_Costs_G[iCurIndex]
				+ XMVectorGetX(XMVector3Length(vMid - XMLoadFloat3(&EntryPos[iCurIndex])));

			// 현재 탐색중인 셀의 G값이 기존 이웃의 G값이 보다 작은 경우만 OpenList에 등록한다. 
			// 등록과 동시에 정렬하기 때문에 같은 셀이 여러 번 OpenList에 들어가더라도 가장 적게 이동한 셀이 선택된다.
			if (fCost_NewG < m_Costs_G[iNeighborIndex])
			{
				// 최소 G값 갱신
				m_Costs_G[iNeighborIndex] = fCost_NewG;

				// 부모 인덱스 갱신
				m_ParentIndices[iNeighborIndex] = iCurIndex;

				XMStoreFloat3(&EntryPos[iNeighborIndex], vMid);
				f32_t fCost_H = XMVectorGetX(XMVector3Length(vGoalPos - vMid));
				OpenList.push({ fCost_NewG + fCost_H, iNeighborIndex });
			}
		}
	}

	// OpenList가 비어져서 while문이 종료되었는데 아직 목표지점을 방문하지 못했다면 false 반환.
	// OpenList에서 GoalIndex를 꺼내서 while문이 종료되었다면 m_Visited는 true가 되어있기 때문에 아래 조건문에 해당하지 않는다.
	if (false == m_Visited[iGoalIndex])
		return false;

	// 1. 셀 경로 채우기 (시작 -> 목표 지점)
	vector<int32_t> Path;
	for (int32_t i = iGoalIndex; i != iStartIndex; i = m_ParentIndices[i])
		Path.push_back(i);
	Path.push_back(iStartIndex);
	reverse(Path.begin(), Path.end());

	// 2. 포탈 생성
	vector<float3_t> Lefts, Rights;
	float3_t vStart, vGoal;
	XMStoreFloat3(&vStart, vStartPos);
	XMStoreFloat3(&vGoal, vGoalPos);

	Lefts.push_back(vStart);
	Rights.push_back(vStart);
	for (size_t i = 0; i + 1 < Path.size(); ++i)
	{
		const auto& pCell = m_Cells[Path[i]];
		for (int32_t j = 0; j < ETOUI(CCell::LINE::END); ++j)
		{
			if (pCell->Get_NeighborIndex(j) != Path[i + 1])	// 다음 경로의 셀과 맞닿은 변인가?
				continue;

			vector_t vA = pCell->Get_Point(CCell::POINT(j));
			vector_t vB = pCell->Get_Point(CCell::POINT((j + 1) % 3));
			vector_t vEdge = vB - vA;
			vector_t vOffset = XMVector3Normalize(vEdge) * min(0.4f, XMVectorGetX(XMVector3Length(vEdge)) * 0.45f);

			float3_t vLeft, vRight;
			XMStoreFloat3(&vLeft, vA + vOffset);
			XMStoreFloat3(&vRight, vB - vOffset);

			Lefts.push_back(vLeft);
			Rights.push_back(vRight);
			break;
		}
	}
	Lefts.push_back(vGoal);
	Rights.push_back(vGoal);

	// 3. Funnel 적용
	float3_t vApex = vStart, vLeft = vStart, vRight = vStart;
	size_t   iApex = 0, iLeft = 0, iRight = 0;

	for (size_t i = 1; i < Lefts.size(); ++i)
	{
		const float3_t& vNewLeft = Lefts[i];
		const float3_t& vNewRight = Rights[i];

		// 오른쪽 다리 좁히기
		if (Side(vApex, vRight, vNewRight) <= 0.f) // 새로운 오른쪽 끝이 안쪽에 있나?
		{
			if (Same(vApex, vRight) || Side(vApex, vLeft, vNewRight) > 0.f) // 시작 or 방금 꺾였을 때 or 왼쪽 다리를 안넘었을 때
			{
				vRight = vNewRight;			// 좁힌다.
				iRight = i;						
			}
			else
			{
				// 꺾이는 지점 추가
				m_Route.push_back(vLeft);

				// Apex 업데이트
				vApex = vLeft;				
				iApex = iLeft;

				// Left, Right 초기화
				vLeft = vApex;
				vRight = vApex;
				iLeft = iApex;
				iRight = iApex;

				i = iApex;					// ++i 되어 iApex+1 부터 돌아와서 다시 탐색
				continue;
			}
		}

		// 왼쪽 다리 좁히기
		if (Side(vApex, vLeft, vNewLeft) >= 0.f)
		{
			if (Same(vApex, vLeft) || Side(vApex, vRight, vNewLeft) < 0.f)
			{
				vLeft = vNewLeft;
				iLeft = i;
			}
			else
			{
				m_Route.push_back(vRight);
				vApex = vRight;
				iApex = iRight;

				vLeft = vApex;
				vRight = vApex;
				iLeft = iApex;
				iRight = iApex;

				i = iApex;
				continue;
			}
		}
	}

	// 마지막 문에서 목표점이 이미 들어갔을 수 있으므로 중복 방지
	if (m_Route.empty() || false == Same(m_Route.back(), vGoal))
		m_Route.push_back(vGoal);

	//// 부모를 타고가면서 m_Rute 채우기
	//for (int32_t iIndex = iGoalIndex; iIndex != iStartIndex; iIndex = m_ParentIndices[iIndex])
	//{
	//	float3_t vPoint = {};
	//	XMStoreFloat3(&vPoint, m_Cells[iIndex]->Get_Center());
	//	m_Route.push_front(vPoint);
	//}
	return true;
}

f32_t CNavigation::Compute_Distance(int32_t iSrcIndex, int32_t iDstIndex) const
{
	return XMVectorGetX(XMVector3Length(
		m_Cells[iDstIndex]->Get_Center() - m_Cells[iSrcIndex]->Get_Center()));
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


