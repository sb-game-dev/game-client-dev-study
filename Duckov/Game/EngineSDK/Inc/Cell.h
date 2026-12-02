#pragma once
#include "Engine_Defines.h"

NS_BEGIN(Engine)
class CCell final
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

private:
	ComPtr<ID3D11Device>			m_pDevice = { nullptr };
	ComPtr<ID3D11DeviceContext>		m_pContext = { nullptr };

private:
	float3_t	m_vPoints[ETOUI(POINT::END)] = {};
	float3_t	m_vNormals[ETOUI(LINE::END)] = {};
	uint32_t	m_iIndex = {};
#ifdef _DEBUG
private:
	shared_ptr<class CVIBuffer_Cell>			m_pVIBuffer = { nullptr };
#endif

public:
	static shared_ptr<CCell> Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pCotext, const float3_t* pPoints, uint32_t iIndex);

};

NS_END