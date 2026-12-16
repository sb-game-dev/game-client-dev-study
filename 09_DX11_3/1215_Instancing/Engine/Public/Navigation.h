#pragma once

#include "Component.h"

NS_BEGIN(Engine)

class ENGINE_DLL CNavigation final : public CComponent
{
public:
	typedef struct tagNavigationDesc
	{
		int32_t			iStartCellIndex = { -1 };
		shared_ptr<class CTransform>	pParentTransform = { nullptr };
	}NAVIGATION_DESC;
private:
	CNavigation(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
public:
	virtual ~CNavigation() = default;

public:
	virtual HRESULT Initialize_Prototype(const tchar_t* pNavigationDataFilePath, const tchar_t* pNavigationNeighborFilePath);
	virtual HRESULT Initialize(void* pArg) override;
public:
	HRESULT SetUp_Neighbors();
	HRESULT SetUp_Neighbors(const tchar_t* pNavigationNeighborFilePath);
	bool_t isMove(fvector_t vResultPos);

	vector_t SetUp_OnNavigation(fvector_t vPosition);

#ifdef _DEBUG
public:
	HRESULT Render();
#endif

private:
	int32_t								m_iCurrentCellIndex = { -1 };
	vector<shared_ptr<class CCell>>		m_Cells;

#ifdef _DEBUG
private:
	shared_ptr<class CShader>		m_pVS = { nullptr };
	shared_ptr<class CShader>		m_pPS = { nullptr };
#endif

public:
	static shared_ptr<CNavigation> Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext, const tchar_t* pNavigationDataFilePath, const tchar_t* pNavigationNeighborFilePath = nullptr);
	virtual shared_ptr<CPrototype> Clone(void* pArg) override;
};

NS_END