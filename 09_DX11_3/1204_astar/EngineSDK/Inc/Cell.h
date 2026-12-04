#pragma once

#include "Engine_Defines.h"

NS_BEGIN(Engine)

class CCell final 
{
public:
	enum POINT { A, B, C, P_END };
	enum LINE { AB, BC, CA, L_END };
private:
	CCell(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
public:
	virtual ~CCell() = default;

public:
	vector_t Get_Center() const;
	vector_t Get_Point(POINT ePoint) const {
		return XMLoadFloat3(&m_vPoints[ePoint]);
	}

	void Set_Neighbor(LINE eLine, shared_ptr<CCell> pNeighbor) {
		m_iNeighborIndices[eLine] = pNeighbor->m_iIndex;
	}void Set_Neighbors(uint32_t* pNeighborIndices) {
		memcpy(m_iNeighborIndices, pNeighborIndices, sizeof uint32_t * 3);
	}
	

public:
	HRESULT Initialize(const float3_t* pPoints, uint32_t iIndex);
	bool_t isIn(fvector_t vResultPos, int32_t* pNeighborIndex);
	bool_t Compare_Points(fvector_t vSourPoint, fvector_t vDestPoint);
	f32_t Compute_Height(fvector_t vPosition);

#ifdef _DEBUG
public:
	HRESULT Render();
#endif

private:
	ComPtr<ID3D11Device>			m_pDevice = { nullptr };
	ComPtr<ID3D11DeviceContext>		m_pContext = { nullptr };

private:
	float3_t			m_vPoints[POINT::P_END] = {};
	float3_t			m_vNormals[LINE::L_END] = {};
	uint32_t			m_iIndex = {};
	int32_t				m_iNeighborIndices[LINE::L_END] = { -1, -1, -1 };

private:
	float4_t			m_vPlane = {};

#ifdef _DEBUG
private:
	shared_ptr<class CVIBuffer_Cell>			m_pVIBuffer = { nullptr };
#endif

public:
	static shared_ptr<CCell> Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext, const float3_t* pPoints, uint32_t iIndex);
};

NS_END