#pragma once
#include "Engine_Defines.h"
NS_BEGIN(Engine)

class CCustomFont final
{
private:
	CCustomFont(ComPtr<ID3D11Device>pDevice, ComPtr<ID3D11DeviceContext> pContext);
public:
	~CCustomFont() = default;

public:
	HRESULT		Initialize(const tchar_t* pFontFilePath);
	void		Render(const tchar_t* pText, fvector_t vPosition, fvector_t vColor);
	float2_t	Measure(const wchar_t* pText);
	float4_t	Measure_DrawBounds(const wchar_t* pText);	// 실제 그려지는 픽셀 범위 (left, top, right, bottom), 그리기 위치 기준

private:
	ComPtr<ID3D11Device>		m_pDevice = { nullptr };
	ComPtr<ID3D11DeviceContext> m_pContext = { nullptr };

private:
	shared_ptr<SpriteBatch>			m_pBatch = { nullptr };
	shared_ptr<SpriteFont>			m_pFont = { nullptr };

public:
	static shared_ptr<CCustomFont> Create(ComPtr<ID3D11Device>pDevice, ComPtr<ID3D11DeviceContext> pContext, const tchar_t* pFontFilePath);
};

NS_END