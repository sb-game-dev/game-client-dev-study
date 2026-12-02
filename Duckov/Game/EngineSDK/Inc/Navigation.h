#pragma once
#include "Component.h"
NS_BEGIN(Engine)
class ENGINE_DLL CNavigation : public CComponent
{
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
	HRESULT Render();
#endif
private:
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