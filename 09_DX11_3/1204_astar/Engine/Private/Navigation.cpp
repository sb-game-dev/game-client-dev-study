#include "Navigation.h"
#include "Cell.h"

#include "GameInstance.h"


CNavigation::CNavigation(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
    : CComponent{ pDevice ,pContext }
{

}

HRESULT CNavigation::Initialize_Prototype(const tchar_t* pNavigationDataFilePath, const tchar_t* pNavigationNeighborFilePath)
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

    if (FAILED(nullptr == pNavigationNeighborFilePath ? SetUp_Neighbors() : SetUp_Neighbors(pNavigationNeighborFilePath)))
        return E_FAIL;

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
    if (nullptr == pArg)
        return S_OK;

    auto        pDesc = static_cast<NAVIGATION_DESC*>(pArg);

    m_iCurrentCellIndex = pDesc->iStartCellIndex;
    if (m_iCurrentCellIndex >= m_Cells.size())
        return E_FAIL;

    pDesc->pParentTransform->Set_State(STATE::POSITION, 
        m_Cells[m_iCurrentCellIndex]->Get_Center());    

    return S_OK;
}

HRESULT CNavigation::SetUp_Neighbors()
{
    for (auto& pSourCell : m_Cells)
    {
        for (auto& pDestCell : m_Cells)
        {
            if (pSourCell == pDestCell)
                continue;

            if (true == pDestCell->Compare_Points(pSourCell->Get_Point(CCell::POINT::A), pSourCell->Get_Point(CCell::POINT::B)))
                pSourCell->Set_Neighbor(CCell::LINE::AB, pDestCell);

            if (true == pDestCell->Compare_Points(pSourCell->Get_Point(CCell::POINT::B), pSourCell->Get_Point(CCell::POINT::C)))
                pSourCell->Set_Neighbor(CCell::LINE::BC, pDestCell);

            if (true == pDestCell->Compare_Points(pSourCell->Get_Point(CCell::POINT::C), pSourCell->Get_Point(CCell::POINT::A)))
                pSourCell->Set_Neighbor(CCell::LINE::CA, pDestCell);
        }
    }
    return S_OK;
}

HRESULT CNavigation::SetUp_Neighbors(const tchar_t* pNavigationNeighborFilePath)
{
    DWORD       dwByte = {};
    HANDLE      hFile = CreateFile(pNavigationNeighborFilePath, GENERIC_READ, 0, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
    if (0 == hFile)
        return E_FAIL;

    uint32_t        iNeighborIndices[3] = {};

    for (auto& pCell : m_Cells)
    {
        ReadFile(hFile, iNeighborIndices, sizeof uint32_t * 3, &dwByte, 0);

        pCell->Set_Neighbors(iNeighborIndices);
    }

    CloseHandle(hFile);

    return S_OK;
}

bool_t CNavigation::isMove(fvector_t vResultPos)
{
    if (-1 == m_iCurrentCellIndex)
        return false;

    int32_t     iNeighborIndex = { -1 };

    /* 움직였는데 내가 원래 존재하던 셀 안에서 움직였다. */
    if (true == m_Cells[m_iCurrentCellIndex]->isIn(vResultPos, &iNeighborIndex))
        return true;

    /* 내가 존재하던 셀 바깥으로 움직였다. */
    else
    {
        /* 나간쪽에 이웃이 있다면 */
        if (-1 != iNeighborIndex)
        {
            while (true)
            {
                if (-1 == iNeighborIndex)
                    return false;

                if (true == m_Cells[iNeighborIndex]->isIn(vResultPos, &iNeighborIndex))
                    break;
            }

            m_iCurrentCellIndex = iNeighborIndex;

            return true;
        }
        else
        {
            return false;
        }
    }        
}

vector_t CNavigation::SetUp_OnNavigation(fvector_t vPosition)
{
    vector_t        vResult = vPosition;

    
    return XMVectorSetY(vResult, m_Cells[m_iCurrentCellIndex]->Compute_Height(vPosition));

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

shared_ptr<CNavigation> CNavigation::Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext, const tchar_t* pNavigationDataFilePath, const tchar_t* pNavigationNeighborFilePath)
{
    auto pInstance = shared_ptr<CNavigation>(new CNavigation(pDevice, pContext));

    if (FAILED(pInstance->Initialize_Prototype(pNavigationDataFilePath, pNavigationNeighborFilePath)))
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
