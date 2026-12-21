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
    return E_NOTIMPL;
}

HRESULT CTarget_Manager::End_MRT()
{
    return E_NOTIMPL;
}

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
