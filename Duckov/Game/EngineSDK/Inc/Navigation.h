#pragma once
#include "Component.h"
NS_BEGIN(Engine)
class ENGINE_DLL CNavigation : public CComponent
{
private:
	typedef struct tagNode
	{
		f32_t		fCost_F = {};
		int32_t		iCellIndex = { -1 };

		bool operator>(const tagNode& other)const
		{
			return fCost_F > other.fCost_F;
		}
	}NODE;

private:
	CNavigation(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
public:
	~CNavigation() = default;

public:
	HRESULT	Initialize_Prototype(const tchar_t* pNavigationDataFilePath);
	HRESULT	Initialize(void* pArg)override;

	// 컴포넌트를 등록할 때 Initialze(pArg)를 호출하게 되는데
	// Set_Owner는 Initialize() 함수 호출 뒤에 하기 때문에 소유자의 Transform을 Initialize에서 받을 수 없음
	// 따라서 Set_Owner() 함수 호출시 현재 위치를 받아와서 현재 셀을 찾게 만든다.
	virtual void	Set_Owner(shared_ptr<class CGameObject> pGameObject)override;
#ifdef _DEBUG
public:
	void	Add_Cell(float3_t* vPoints);
	void	Add_Cell(shared_ptr<class CCell> pCell) { m_Cells.push_back(pCell); }
	void	Delete_PreCell() { m_Cells.pop_back(); }
	const vector<shared_ptr<class CCell>>& Get_Cells() { return m_Cells; }
	const shared_ptr<class CCell>& Get_CurCell() { return m_Cells[m_iCurrentCellIndex]; }
	HRESULT Render();
	
#endif

public:
	void		Reset_CurrentCell(fvector_t vPos) { m_iCurrentCellIndex = Find_CellIndex(vPos); }
	bool_t		Can_Move(fvector_t vResultPos);
	vector_t	On_Navigation(fvector_t vPosition);
	bool_t		Raycast(fvector_t vStart, fvector_t vEnd, int32_t iStartCell, int32_t iTargetCell)const;
	void		Set_CellActive(bool_t bActive, int32_t iCellIndex);
	void		Get_CollisionCellIndices(BoundingOrientedBox& OBB, vector<int32_t>& OutIndices)const;
	void		Add_DeActiveCnt(int32_t iCellIndex);
	void		Subtract_DeActiveCnt(int32_t iCellIndex);

public:
	int32_t				Get_CurrentCellIndex() const { return m_iCurrentCellIndex; }
	int32_t				Find_CellIndex(fvector_t vPosition);
	bool_t				Make_Route(int32_t iGoalIndex, fvector_t vStartPos, fvector_t vGoalPos);
	list<float3_t>&		Get_Route() { return m_Route; }
	int32_t				Get_RoutGoalIndex() const { return m_iRoutGoalIndex; }


private:
	int32_t								m_iCurrentCellIndex = { -1 };
	vector<shared_ptr<class CCell>>		m_Cells;

private:
	vector<int32_t>		m_ParentIndices;	// i번 셀이 어느셀을 거쳐 왔는지
	vector<f32_t>		m_Costs_G;			// 시작에서 i번 셀까지의 최소 누적 거리
	vector<bool_t>		m_Visited;			// CloseList
	
	// OpenList는 따로 멤버로 두지 않는다. 탐색 한 번동안만 사용하는 데이터이기 때문에  지역변수로 사용
	
	list<float3_t>		m_Route;
	int32_t				m_iRoutGoalIndex = { -1 };

private:
	f32_t				Compute_Distance(int32_t iSrcIndex, int32_t iDstIndex)const;

#ifdef _DEBUG
private:
	shared_ptr<class CVertexShader>		m_pVS = { nullptr };
	shared_ptr<class CPixelShader>		m_pPS = { nullptr };
#endif

public:
	static shared_ptr<CNavigation> Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext, const tchar_t* pNavigationDataFilePath = nullptr);
	virtual shared_ptr<CPrototype> Clone(void* pArg) override;
};

NS_END