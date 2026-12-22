#include "Target_Manager.h"

CTarget_Manager::CTarget_Manager(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
    : m_pDevice { pDevice }
    , m_pContext { pContext }
{
}

HRESULT CTarget_Manager::Add_RenderTarget(const wstring_t& strTargetTag, uint32_t iWidth, uint32_t iHeight, DXGI_FORMAT ePixelFormat, const float4_t& vClearColor)
{
    if (nullptr != Find_RenderTarget(strTargetTag))
        return E_FAIL;

    auto    pRenderTarget = CRenderTarget::Create(m_pDevice, m_pContext, iWidth, iHeight, ePixelFormat, vClearColor);
    if (nullptr == pRenderTarget)
        return E_FAIL;

    m_RenderTargets.emplace(strTargetTag, pRenderTarget);

    return S_OK;
}

HRESULT CTarget_Manager::Add_MRT(const wstring_t& strMRTTag, const wstring_t& strTargetTag)
{
    auto    pRenderTarget = Find_RenderTarget(strTargetTag);
    if (nullptr == pRenderTarget)
        return E_FAIL;

    auto    pMRTList = Find_MRT(strMRTTag);

    if (nullptr == pMRTList)
    {
        list<shared_ptr<CRenderTarget>>     MRTList;
        MRTList.push_back(pRenderTarget);
        m_MRTs.emplace(strMRTTag, MRTList);
    }
    else
        pMRTList->push_back(pRenderTarget);
        
    return S_OK;
}

HRESULT CTarget_Manager::Begin_MRT(const wstring_t& strMRTTag)
{
    /* 장치에 동시에 바인디오디어야하는 타겟등르 장치에 한꺼번에 셋휴ㅐ준다. */
    auto        pMRTList = Find_MRT(strMRTTag);
    if (nullptr == pMRTList)
        return E_FAIL;

    m_pContext->OMGetRenderTargets(1, &m_pBackBufferRTV, &m_pOriginalDSV);

    ID3D11RenderTargetView* pRTVs[8] = { nullptr };

    uint32_t        iNumRenderTargets = {};

    for (auto& pRenderTarget : *pMRTList)
    {
        pRTVs[iNumRenderTargets++] = pRenderTarget->Get_RTV();
    }

    m_pContext->OMSetRenderTargets(iNumRenderTargets, pRTVs, m_pOriginalDSV.Get());

    return S_OK;
}

HRESULT CTarget_Manager::End_MRT()
{
    ID3D11RenderTargetView* pRTVs[8] = { m_pBackBufferRTV.Get() };

    m_pContext->OMSetRenderTargets(8, pRTVs, m_pOriginalDSV.Get());

    return S_OK;
}

#ifdef _DEBUG

HRESULT CTarget_Manager::Ready_Debug(const wstring_t& strTargetTag, f32_t fX, f32_t fY, f32_t fSizeX, f32_t fSizeY)
{
    auto    pRenderTarget = Find_RenderTarget(strTargetTag);
    if (nullptr == pRenderTarget)
        return E_FAIL;
    return pRenderTarget->Ready_Debug(fX, fY, fSizeX, fSizeY);
}

HRESULT CTarget_Manager::Render_Debug(const wstring_t& strMRTTag, shared_ptr<CVIBuffer_Rect> pVIBuffer)
{
    auto        pMRTList = Find_MRT(strMRTTag);
    if (nullptr == pMRTList)
        return E_FAIL;

    for (auto& pRenderTarget : *pMRTList)
    {
        if (nullptr != pRenderTarget)
            pRenderTarget->Render(pVIBuffer);
    }

    return S_OK;
}

#endif

shared_ptr<CRenderTarget> CTarget_Manager::Find_RenderTarget(const wstring_t& strTargetTag)
{
    auto    iter = m_RenderTargets.find(strTargetTag);
    if (iter == m_RenderTargets.end())
        return nullptr;
       
    return iter->second;
}

list<shared_ptr<CRenderTarget>>* CTarget_Manager::Find_MRT(const wstring_t& strMRTTag)
{
    auto    iter = m_MRTs.find(strMRTTag);
    if (iter == m_MRTs.end())
        return nullptr;

    return &iter->second;
}

unique_ptr<CTarget_Manager> CTarget_Manager::Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
{
    return unique_ptr<CTarget_Manager>(new CTarget_Manager(pDevice, pContext));
}
