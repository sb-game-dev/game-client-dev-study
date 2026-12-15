#pragma once
#include "Engine_Defines.h"

NS_BEGIN(Engine)
class CFontManager final
{
private:
	CFontManager(ComPtr<ID3D11Device>pDevice, ComPtr<ID3D11DeviceContext>pContext);
public:
	~CFontManager() = default;

public:
	HRESULT		Add_Font(const wstring_t& strFontTag, const tchar_t* pFontFilePath);
	void		Draw_Font(const wstring_t& strFontTag, const tchar_t* pText, fvector_t vPosition, fvector_t vColor);
	float2_t	Measure_Font(const wstring_t& strFontTag, const tchar_t* pText);
	float4_t	Measure_FontBounds(const wstring_t& strFontTag, const tchar_t* pText);

private:
	ComPtr<ID3D11Device>			m_pDevice = { nullptr };
	ComPtr<ID3D11DeviceContext>		m_pContext = { nullptr };

private:
	map<const wstring_t, shared_ptr<class CCustomFont>> m_Fonts;
private:
	shared_ptr<class CCustomFont> Find_Font(const wstring_t& strFontTag);

public:
	static unique_ptr<CFontManager> Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext>pContext);
};

NS_END