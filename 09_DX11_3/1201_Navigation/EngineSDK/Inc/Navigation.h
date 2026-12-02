#pragma once

#include "Component.h"

NS_BEGIN(Engine)

class ENGINE_DLL CNavigation final : public CComponent
{
private:
	CNavigation(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
public:
	virtual ~CNavigation() = default;

public:
	virtual HRESULT Initialize_Prototype(const tchar_t* pNavigationDataFilePath);
	virtual HRESULT Initialize(void* pArg) override;

#ifdef _DEBUG
public:
	HRESULT Render();
#endif

private:
	vector<shared_ptr<class CCell>>		m_Cells;

#ifdef _DEBUG
private:
	shared_ptr<class CShader>		m_pVS = { nullptr };
	shared_ptr<class CShader>		m_pPS = { nullptr };
#endif

public:
	static shared_ptr<CNavigation> Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext, const tchar_t* pNavigationDataFilePath);
	virtual shared_ptr<CPrototype> Clone(void* pArg) override;
};

NS_END