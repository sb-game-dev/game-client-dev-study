#include "GeometryShader.h"

CGeometryShader::CGeometryShader(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
	: CShader { pDevice, pContext }
{
}

HRESULT CGeometryShader::Initialize_Prototype(const tchar_t* pShaderFilePath, const char_t* pEntryPoint, const char_t* pTarget)
{
    uint32_t        iFlag = {};

#ifdef _DEBUG
    iFlag |= D3DCOMPILE_SKIP_OPTIMIZATION | D3DCOMPILE_DEBUG;
#else
    iFlag |= D3DCOMPILE_OPTIMIZATION_LEVEL1;
#endif    

    if (FAILED(D3DCompileFromFile(pShaderFilePath, nullptr, D3D_COMPILE_STANDARD_FILE_INCLUDE, pEntryPoint, pTarget, iFlag, 0, &m_pShaderByteCode, nullptr)))
        return E_FAIL;

    if (FAILED(m_pDevice->CreateGeometryShader(m_pShaderByteCode->GetBufferPointer(), m_pShaderByteCode->GetBufferSize(), nullptr, &m_pGS)))
        return E_FAIL;

	return S_OK;
}

HRESULT CGeometryShader::Initialize(void* pArg)
{
	return S_OK;
}

HRESULT CGeometryShader::Begin()
{
    m_pContext->GSSetShader(m_pGS.Get(), nullptr, 0);

    return S_OK;
}

shared_ptr<CGeometryShader> CGeometryShader::Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext, const tchar_t* pShaderFilePath, const char_t* pEntryPoint, const char_t* pTarget)
{
    auto pInstance = shared_ptr<CGeometryShader>(new CGeometryShader(pDevice, pContext));

    if (FAILED(pInstance->Initialize_Prototype(pShaderFilePath, pEntryPoint, pTarget)))
    {
        MSG_BOX("Failed to Created : CGeometryShader");
        pInstance.reset();
    }

    return pInstance;
}


shared_ptr<CPrototype> CGeometryShader::Clone(void* pArg)
{
    auto pInstance = shared_ptr<CGeometryShader>(new CGeometryShader(*this));

    if (FAILED(pInstance->Initialize(pArg)))
    {
        MSG_BOX("Failed to Cloned : CGeometryShader");
        pInstance.reset();
    }

    return pInstance;
}