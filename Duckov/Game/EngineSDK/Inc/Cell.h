#pragma once
#include "Engine_Defines.h"

NS_BEGIN(Engine)
class ENGINE_DLL CCell final
{
public:
	enum class POINT { A, B, C, END };
	enum class LINE { AB, BC, CA, END };

private:
	CCell(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
public:
	~CCell() = default;
public:
	HRESULT Initialize(const float3_t* pPoints, uint32_t iIndex);

#ifdef _DEBUG
public:
	HRESULT	Render();
#endif

public:
	vector_t Get_Center() const;
	int32_t  Get_NeighborIndex(int32_t iIndex)const {
		return m_iNeighborIndices[iIndex];
	}
	uint32_t Get_Index()const {
		return m_iIndex;
	}
	vector_t Get_Point(POINT ePoint)const { 
		return XMLoadFloat3(&m_vPoints[ETOUI(ePoint)]); 
	}

	void Set_Neighbor(LINE eLine, shared_ptr<CCell> pNeighbor) {
		m_iNeighborIndices[ETOUI(eLine)] = pNeighbor->m_iIndex; 
	}

	void Set_NeighborIndex(LINE eLine, int32_t iNeighborIndex) {
		m_iNeighborIndices[ETOUI(eLine)] = iNeighborIndex;
	}

	vector_t Get_SlideDir(fvector_t vResultPos, fvector_t vDir);

	// 셀 안에 vResultPos가 있는지 확인 -> 만약 셀 밖에 있다면 라인과 닿아있는 이웃 인덱스로 pNeighborIndex를 갱신해준다.
	bool_t isIn(fvector_t vResultPos, int32_t* pNeighborIndex);
	bool_t isInWithoutActive(fvector_t vResultPos, int32_t* pNeighborIndex);

	// 이웃 등록시 점 비교
	bool_t Compare_Points(fvector_t vSourcePoint, fvector_t vDestPoint);

	f32_t	Compute_Height(fvector_t vPosition);
	void	SetActive(bool_t bActive) { Is_Active = bActive; }
	bool_t	Get_Active() { return Is_Active; }
	void	Add_DeActiveCnt();
	void	Subtract_DeActiveCnt();

private:
	ComPtr<ID3D11Device>			m_pDevice = { nullptr };
	ComPtr<ID3D11DeviceContext>		m_pContext = { nullptr };

private:
	float3_t	m_vPoints[ETOUI(POINT::END)] = {};
	float3_t	m_vNormals[ETOUI(LINE::END)] = {};
	uint32_t	m_iIndex = {};
	int32_t		m_iNeighborIndices[ETOUI(LINE::END)] = { -1,-1,-1 };
	float4_t	m_vPlane = {};
	
	bool_t		Is_Active = { true };
	uint32_t	m_iDeActiveCnt = {};

#ifdef _DEBUG
private:
	shared_ptr<class CVIBuffer_Cell>			m_pVIBuffer = { nullptr };
#endif

public:
	static shared_ptr<CCell> Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pCotext, const float3_t* pPoints, uint32_t iIndex);

};

NS_END