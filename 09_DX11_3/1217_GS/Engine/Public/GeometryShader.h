#pragma once

#include "Shader.h"

NS_BEGIN(Engine)

class ENGINE_DLL CGeometryShader final : public CShader
{
private:
	CGeometryShader(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
public:
	virtual ~CGeometryShader() = default;


public:
	virtual HRESULT Initialize_Prototype(const tchar_t* pShaderFilePath, const char_t* pEntryPoint, const char_t* pTarget);
	virtual HRESULT Initialize(void* pArg) override;
	virtual HRESULT Begin() override;
private:
	ComPtr<ID3D11GeometryShader>				m_pGS = {nullptr};	

public:
	static shared_ptr<CGeometryShader> Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext, const tchar_t* pShaderFilePath, const char_t* pEntryPoint = "main", const char_t* pTarget = "gs_5_0");
	virtual shared_ptr<CPrototype> Clone(void* pArg) override;
};

NS_END