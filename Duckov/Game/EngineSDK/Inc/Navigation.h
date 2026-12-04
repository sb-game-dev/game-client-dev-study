#pragma once
#include "Component.h"
NS_BEGIN(Engine)
class ENGINE_DLL CNavigation : public CComponent
{
public:
	typedef struct tagNavigationDesc
	{
		shared_ptr<class CTransform>	pParentTransform = { nullptr };
	}NAVIGATION_DESC;
private:
	CNavigation(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
public:
	~CNavigation() = default;

public:
	HRESULT	Initialize_Prototype(const tchar_t* pNavigationDataFilePath);
	HRESULT	Initialize(void* pArg)override;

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
	bool_t		Can_Move(fvector_t vResultPos);
	vector_t	On_Navigation(fvector_t vPosition);

private:
	int32_t								m_iCurrentCellIndex = { -1 };
	vector<shared_ptr<class CCell>>		m_Cells;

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