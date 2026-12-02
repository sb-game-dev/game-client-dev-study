#include "Navigation.h"
#include "Cell.h"

#include "GameInstance.h"

CNavigation::CNavigation(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
    : CComponent{ pDevice ,pContext }
{

}

HRESULT CNavigation::Initialize_Prototype(const tchar_t* pNavigationDataFilePath)
{
    DWORD       dwByte = {};
    HANDLE      hFile = CreateFile(pNavigationDataFilePath, GENERIC_READ, 0, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
    if (0 == hFile)
        return E_FAIL;

    float3_t    vPoints[3] = {};

    while (true)
    {
        ReadFile(hFile, vPoints, sizeof float3_t * 3, &dwByte, nullptr);
        if (0 == dwByte)
            break;

        auto        pCell = CCell::Create(m_pDevice, m_pContext, vPoints, m_Cells.size());
        if (nullptr == pCell)
            return E_FAIL;

        m_Cells.push_back(pCell);
    }

#ifdef _DEBUG
    m_pVS = CVertexShader::Create(m_pDevice, m_pContext, TEXT("../../EngineSDK/hlsl/VS_Cell.hlsl"), VTXPOS::ElementDesc, VTXPOS::iNumElments);
    if (nullptr == m_pVS)
        return E_FAIL;

    m_pPS = CPixelShader::Create(m_pDevice, m_pContext, TEXT("../../EngineSDK/hlsl/PS_Cell.hlsl"));
    if (nullptr == m_pPS)
        return E_FAIL;

#endif


    return S_OK;
}

HRESULT CNavigation::Initialize(void* pArg)
{
    return S_OK;
}

#ifdef _DEBUG

HRESULT CNavigation::Render()
{
    m_pVS->Begin();
    m_pPS->Begin();

    for (auto& pCell : m_Cells)
    {
        if (nullptr != pCell)
            pCell->Render();
    }

    return S_OK;
}

#endif

shared_ptr<CNavigation> CNavigation::Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext, const tchar_t* pNavigationDataFilePath)
{
    auto pInstance = shared_ptr<CNavigation>(new CNavigation(pDevice, pContext));

    if (FAILED(pInstance->Initialize_Prototype(pNavigationDataFilePath)))
    {
        MSG_BOX("Failed to Created : CNavigation");
        pInstance.reset();
    }

    return pInstance;
}


shared_ptr<CPrototype> CNavigation::Clone(void* pArg)
{
    auto pInstance = shared_ptr<CNavigation>(new CNavigation(*this));

    if (FAILED(pInstance->Initialize(pArg)))
    {
        MSG_BOX("Failed to Cloned : CNavigation");
        pInstance.reset();
    }

    return pInstance;
}
