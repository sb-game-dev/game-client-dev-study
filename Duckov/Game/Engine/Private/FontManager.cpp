#include "FontManager.h"
#include "CustomFont.h"
CFontManager::CFontManager(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
    : m_pDevice{ pDevice }
    , m_pContext{ pContext }
{
}

HRESULT CFontManager::Add_Font(const wstring_t& strFontTag, const tchar_t* pFontFilePath)
{
    if (nullptr != Find_Font(strFontTag))
        return E_FAIL;

    auto pFont = CCustomFont::Create(m_pDevice, m_pContext, pFontFilePath);
    if (nullptr == pFont)
        return E_FAIL;
    m_Fonts.emplace(strFontTag, pFont);
    return S_OK;
}

void CFontManager::Draw_Font(const wstring_t& strFontTag, const tchar_t* pText, fvector_t vPosition, fvector_t vColor)
{
    auto pFont = Find_Font(strFontTag);
    if (nullptr == pFont)
        return;
    pFont->Render(pText, vPosition, vColor);
}

float2_t CFontManager::Measure_Font(const wstring_t& strFontTag, const tchar_t* pText)
{
    auto pFont = Find_Font(strFontTag);
    if (nullptr == pFont)
        return float2_t(0.f, 0.f);
    return pFont->Measure(pText);
}

float4_t CFontManager::Measure_FontBounds(const wstring_t& strFontTag, const tchar_t* pText)
{
    auto pFont = Find_Font(strFontTag);
    if (nullptr == pFont)
        return float4_t(0.f, 0.f, 0.f, 0.f);
    return pFont->Measure_DrawBounds(pText);
}

shared_ptr<class CCustomFont> CFontManager::Find_Font(const wstring_t& strFontTag)
{
    auto iter = m_Fonts.find(strFontTag);
    if (iter == m_Fonts.end())
        return nullptr;
    return iter->second;
}

unique_ptr<CFontManager> CFontManager::Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
{
    return unique_ptr<CFontManager>(new CFontManager(pDevice, pContext));
}
