#include "CustomFont.h"

CCustomFont::CCustomFont(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
    : m_pDevice{ pDevice }
    , m_pContext{ pContext }
{
}

HRESULT CCustomFont::Initialize(const tchar_t* pFontFilePath)
{
    m_pFont = make_shared<SpriteFont>(m_pDevice.Get(), pFontFilePath);
    m_pBatch = make_shared<SpriteBatch>(m_pContext.Get());
    return S_OK;
}

void CCustomFont::Render(const tchar_t* pText, fvector_t vPosition, fvector_t vColor)
{
    m_pBatch->Begin();
    m_pFont->DrawString(m_pBatch.get(), pText, vPosition, vColor, 0.f, XMVectorSet(0.f, 0.f, 0.f, 1.f), 1.f);
    m_pBatch->End();
}

float2_t CCustomFont::Measure(const wchar_t* pText)
{
    float2_t vSize{};
    XMStoreFloat2(&vSize, m_pFont->MeasureString(pText));
    return vSize;
}

float4_t CCustomFont::Measure_DrawBounds(const wchar_t* pText)
{
    // MeasureString 높이는 줄 간격이라 글자 아래 여백까지 포함됨 -> 실제 글자 픽셀 범위가 필요할 때 사용
    RECT rc = m_pFont->MeasureDrawBounds(pText, XMFLOAT2(0.f, 0.f));
    return float4_t((f32_t)rc.left, (f32_t)rc.top, (f32_t)rc.right, (f32_t)rc.bottom);
}

shared_ptr<CCustomFont> CCustomFont::Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext, const tchar_t* pFontFilePath)
{
    auto pInstance = shared_ptr<CCustomFont>(new CCustomFont(pDevice, pContext));
    if (FAILED(pInstance->Initialize(pFontFilePath)))
    {
        MSG_BOX("Failed to Create : CCustomFont");
        pInstance.reset();
    }
    return pInstance;
}
