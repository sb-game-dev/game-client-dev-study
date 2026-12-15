#pragma once

#include "Client_Defines.h"
#include "PartObject.h"
NS_BEGIN(SelectOption_UI)
// 위치 좌표 : 직교 공간 (화면 중앙 원점, x 오른쪽, y 위쪽, 1 = 1px). LEFT/TOP 은 사각형의 왼쪽 변 x, 위쪽 변 y
// 무기 칸 
constexpr f32_t OPTION_HEIGHT = 31.25f, OPTION_STEP = 37.5f;		// 옵션 높이, 옵션세로 간격(옵션 너비는 글자 길이에 맞춰 설정)
constexpr f32_t OPTION_RADIUS = 15.625f;

constexpr f32_t FBOX_SIZE = 20.f;
constexpr f32_t FBOX_RADIUS = 4.375f;

constexpr f32_t CIRCLE_SIZE = 7.5f;

constexpr f32_t ARROW_SIZE = 20.f;
constexpr f32_t ARROW_GAP = 15.625f;
constexpr f32_t ARROW_BOB = 1.875f; 

constexpr float4_t COLOR_SELECT = { 0.294f, 0.635f, 0.831f, 0.675f };
constexpr float4_t COLOR_NONSELECT = { 0.f, 0.188f, 0.294f, 0.675f };
constexpr float4_t COLOR_WHITE = { 1.f, 1.f, 1.f, 1.f };
constexpr float4_t COLOR_BLACK = { 0.f, 0.f, 0.f, 1.f };


NS_END

NS_BEGIN(Client)

class CSelectOption : public CPartObject
{
public:
	typedef struct tagSelectOptionDesc : public CPartObject::PARTOBJECT_DESC
	{
		shared_ptr<CTransform>		pPlayerTransform = { nullptr };
		shared_ptr<class CInven>	pInven = { nullptr };
		vector<wstring_t>			Options;
	}SELECTOPTION_DESC;

private:
	CSelectOption(ComPtr<ID3D11Device>pDevice, ComPtr<ID3D11DeviceContext>pContext);
public:
	~CSelectOption() = default;

public:
	virtual		HRESULT		Initialize_Prototype() override;
	virtual		HRESULT		Initialize(void* pArg) override;
	virtual		void		Priority_Update(f32_t fDeltaTime)override;
	virtual		void		Update(f32_t fDeltaTime)override;
	virtual		void		Late_Update(f32_t fDeltaTime)override;
	virtual		HRESULT		Render() override;

	int32_t Get_ConfirmedIndex()
	{
		int32_t i = m_iConfirmedIndex;
		m_iConfirmedIndex = -1;
		return i;
	}

private:
	shared_ptr<CTexture>			m_pTexCom;
	shared_ptr<CVertexShader>		m_pVSCom;
	shared_ptr<CPixelShader>		m_pPSCom;
	ComPtr<ID3D11Buffer>			m_pVB = { nullptr };
	ComPtr<ID3D11Buffer>			m_pIB = { nullptr };
	uint32_t						m_iIndexCnt = {};
	ComPtr<ID3D11Buffer>			m_pInstanceVB;
	static constexpr uint32_t		m_iMaxInstance = 1024;
	vector<VTXUI_INSTANCE>			m_Instances;

private:
	weak_ptr<class CInven>			m_pInven;
	bool_t							m_bPlayerClose = { false };

	weak_ptr<CTransform>			m_pPlayerTransform;
	vector<wstring_t>				m_Options;
	int32_t							m_iSelectedIndex = {};
	int32_t							m_iConfirmedIndex = { -1 };

	vector<float2_t>				m_Font_Position = {};
	float2_t						m_fFBox_Position = {};

	f32_t							m_fArrow_OffsetY = {};
	f32_t							m_fArrowTime = {};

	f32_t							m_fOptionPopUpTime = {};
	f32_t							m_fOptionPopUpScale = { 1.f };
	bool_t							m_bChangeOption = { false };

private:
	HRESULT					Ready_Components();
	HRESULT					Ready_InstanceBuffer();
	void					Build_Instances();

	void					Push_Rect(f32_t fLeft, f32_t fTop, f32_t fWidth, f32_t fHeight, float4_t vColor, f32_t fRadius = 0.f, f32_t fBorder = 0.f);// fBorder : 외곽선 두께
	void					Push_Bar(f32_t fLeft, f32_t fTop, f32_t fWidth, f32_t fHeight, f32_t fRatio, float4_t vBgColor, float4_t vFillColor, f32_t fRadius);
	void					Push_Icon(f32_t fLeft, f32_t fTop, f32_t fWidth, f32_t fHeight, int32_t iIcon, f32_t fAlpha = 1.f);

public:
	static shared_ptr<CSelectOption>	Create(ComPtr<ID3D11Device>pDevice, ComPtr<ID3D11DeviceContext>pContext);
	shared_ptr<CPrototype>	Clone(void* pArg) override;
};

NS_END