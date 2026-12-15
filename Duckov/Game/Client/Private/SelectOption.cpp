#include "SelectOption.h"
#include "Inven.h"
using namespace SelectOption_UI;


CSelectOption::CSelectOption(ComPtr<ID3D11Device>pDevice, ComPtr<ID3D11DeviceContext>pContext)
	: CPartObject{ pDevice,pContext }
{

}


HRESULT CSelectOption::Initialize_Prototype()
{
	if (FAILED(__super::Initialize_Prototype()))
		return E_FAIL;
	VTXNORM vertices[] =
	{
		{ float3_t(-0.5f, -0.5f, 0.f), float3_t(0.f, 0.f, -1.f), float2_t(0.f, 1.f) },
		{ float3_t(-0.5f, +0.5f, 0.f), float3_t(0.f, 0.f, -1.f), float2_t(0.f, 0.f) },
		{ float3_t(+0.5f, +0.5f, 0.f), float3_t(0.f, 0.f, -1.f), float2_t(1.f, 0.f) },
		{ float3_t(+0.5f, -0.5f, 0.f), float3_t(0.f, 0.f, -1.f), float2_t(1.f, 1.f) },
	};

	// 정점 버퍼 생성
	D3D11_BUFFER_DESC   VBDesc{};
	VBDesc.ByteWidth = sizeof(vertices);
	VBDesc.Usage = D3D11_USAGE_IMMUTABLE;
	VBDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;

	D3D11_SUBRESOURCE_DATA  VBData{};
	VBData.pSysMem = vertices;
	if (FAILED(m_pDevice->CreateBuffer(&VBDesc, &VBData, &m_pVB)))
		return E_FAIL;
	// 인덱스 정보
	UINT indices[] = {
		0, 1, 2,
		0, 2, 3,
	};

	// 인덱스 버퍼 생성
	D3D11_BUFFER_DESC IBDesc{};
	IBDesc.ByteWidth = sizeof(indices);
	IBDesc.Usage = D3D11_USAGE_IMMUTABLE;
	IBDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;

	D3D11_SUBRESOURCE_DATA IBData{};
	IBData.pSysMem = indices;
	m_iIndexCnt = size(indices);
	if (FAILED(m_pDevice->CreateBuffer(&IBDesc, &IBData, &m_pIB)))
		return E_FAIL;
	return S_OK;
}

HRESULT CSelectOption::Initialize(void* pArg)
{
	if (FAILED(__super::Initialize(pArg)))
		return E_FAIL;


	if (nullptr != pArg)
	{
		auto pDesc = static_cast<SELECTOPTION_DESC*>(pArg);
		m_pPlayerTransform = pDesc->pPlayerTransform;
		m_Options = pDesc->Options;
		m_pInven = pDesc->pInven;
	}


	if (FAILED(Ready_Components()))
		return E_FAIL;
	if (FAILED(Ready_InstanceBuffer()))
		return E_FAIL;
	return S_OK;
}

void CSelectOption::Priority_Update(f32_t fDeltaTime)
{
	auto pPlayerTransform = m_pPlayerTransform.lock();
	vector_t vPos = m_pParentTransformCom->Get_State(STATE::POSITION);
	if (nullptr != pPlayerTransform)
	{
		auto vPlayerPos = pPlayerTransform->Get_State(STATE::POSITION);
		if (XMVectorGetX(XMVector3Length(vPlayerPos - vPos)) > g_fPlayerCloseUI)
			m_bPlayerClose = false;
		else
			m_bPlayerClose = true;
	}

	if (false == m_bPlayerClose)
		return;
	__super::Priority_Update(fDeltaTime);
	
}

void CSelectOption::Update(f32_t fDeltaTime)
{
	if (false == m_bPlayerClose)
		return;
	__super::Update(fDeltaTime);


	if (CGameInstance::Get().Key_Down(DIK_F))
		m_iConfirmedIndex = m_iSelectedIndex;

	if (m_Options.size() <= 1)
		return;

	// 마우스 휠 or 키보드 위아래 방향키 입력
	// F키 입력 -> 선택한 옵션의 인덱스 반환

	int32_t iWheel = CGameInstance::Get().Get_DIMouseMove(DIMM::WHEEL);
	bool_t bUp = CGameInstance::Get().Key_Down(DIK_UP) || iWheel > 0;
	bool_t bDown = CGameInstance::Get().Key_Down(DIK_DOWN) || iWheel < 0;
	int32_t iCount = ETOI(m_Options.size());

	if (bUp)
		m_iSelectedIndex = (m_iSelectedIndex - 1 + iCount) % iCount;
	else if (bDown)
		m_iSelectedIndex = (m_iSelectedIndex + 1) % iCount;

	m_fArrowTime += fDeltaTime;
	m_fArrow_OffsetY = ARROW_BOB * sinf(m_fArrowTime * 15.f);

	//if (m_bChangeOption == true && m_fOptionPopUpTime < XM_PI)
	//{
	//	m_fOptionPopUpTime += fDeltaTime * 50.f;
	//	m_fOptionPopUpScale = 0.2f * sinf(m_fOptionPopUpTime) + 1.f;
	//}
	//else
	//{
	//	m_fOptionPopUpTime = 0.f;
	//	m_fOptionPopUpScale = 1.f;
	//	m_bChangeOption = false;
	//}

}

void CSelectOption::Late_Update(f32_t fDeltaTime)
{
	if (false == m_bPlayerClose)
		return;
	__super::Late_Update(fDeltaTime);
	
	if (true == m_pInven.lock()->Is_Open())
		return;
	CGameInstance::Get().Add_RenderGroup(RENDERID::ALPHA_UI, dynamic_pointer_cast<CGameObject>(shared_from_this()));
}

HRESULT CSelectOption::Render()
{
	//---------------- 인스턴스 버퍼 준비 ----------------//
	Build_Instances();

	//---------------- 사각형 그리기 ----------------//
	if (m_Instances.empty())
		return S_OK;
	uint32_t iCount = min((uint32_t)m_Instances.size(), m_iMaxInstance);

	D3D11_MAPPED_SUBRESOURCE tMapped{};
	if (FAILED(m_pContext->Map(m_pInstanceVB.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &tMapped)))
		return E_FAIL;
	memcpy(tMapped.pData, m_Instances.data(), sizeof(VTXUI_INSTANCE) * iCount);
	m_pContext->Unmap(m_pInstanceVB.Get(), 0);

	ID3D11Buffer* pVBs[] = { m_pVB.Get(), m_pInstanceVB.Get() };
	uint32_t iStrides[] = { sizeof(VTXNORM), sizeof(VTXUI_INSTANCE) };
	uint32_t iOffsets[] = { 0, 0 };
	m_pContext->IASetVertexBuffers(0, 2, pVBs, iStrides, iOffsets);
	m_pContext->IASetIndexBuffer(m_pIB.Get(), DXGI_FORMAT_R32_UINT, 0);
	m_pContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	if (FAILED(m_pVSCom->Begin()))
		return E_FAIL;

	if (FAILED(m_pPSCom->Begin()))
		return E_FAIL;

	if (FAILED(m_pTexCom->Set_TexturePS(0, 0)))     
		return E_FAIL;

	m_pContext->DrawIndexedInstanced(m_iIndexCnt, iCount, 0, 0, 0);

	//---------------- 폰트 ----------------//
	for (uint32_t i = 0; i < ETOUI(m_Options.size()); ++i)
	{
		f32_t x = m_Font_Position[i].x + g_iWinSizeX * 0.5f;
		f32_t y = g_iWinSizeY * 0.5f - m_Font_Position[i].y;
		CGameInstance::Get().Draw_Font(TEXT("Font_18"), m_Options[i].c_str(),
			XMVectorSet(x, y, 0.f, 0.f),
			XMLoadFloat4(&COLOR_WHITE));
	}
	f32_t x = m_fFBox_Position.x + g_iWinSizeX * 0.5f;
	f32_t y = g_iWinSizeY * 0.5f - m_fFBox_Position.y;
	CGameInstance::Get().Draw_Font(TEXT("Font_12"),TEXT("F"),
		XMVectorSet(x, y, 0.f, 0.f),
		XMLoadFloat4(&COLOR_BLACK));

	return S_OK;
}


void CSelectOption::Build_Instances()
{
	// 인스턴스 초기화
	m_Instances.clear();

	vector_t vPos = m_pParentTransformCom->Get_State(STATE::POSITION);
	matrix_t matVP = CGameInstance::Get().Get_Perspective_Transform(D3DTS::VIEW) * CGameInstance::Get().Get_Perspective_Transform(D3DTS::PROJ);
	vector_t vNDC = XMVector3TransformCoord(vPos, matVP);

	f32_t x = XMVectorGetX(vNDC) * g_iWinSizeX * 0.5f;
	f32_t y = XMVectorGetY(vNDC) * g_iWinSizeY * 0.5f;


	m_Font_Position.clear();

	for (uint32_t i = 0; i < ETOUI(m_Options.size()); ++i)
	{
		f32_t fStartX = x + 28.75f;
		f32_t fStartY = y + ETOUI(m_Options.size()) * OPTION_HEIGHT * 0.5f - i * OPTION_STEP;

		float2_t vSize = CGameInstance::Get().Measure_Font(TEXT("Font_18"), m_Options[i].c_str());

		if (m_Options.size() > 1)
			fStartX += FBOX_SIZE;
		// 글자를 옵션 칸의 세로 가운데에 배치
		// 실제 글자 픽셀의 세로 중심((top + bottom) / 2)이 칸 중심에 오도록 그리기 위치를 올림 (직교 공간은 y 위쪽)
		float4_t vBounds = CGameInstance::Get().Measure_FontBounds(TEXT("Font_18"), m_Options[i].c_str());
		m_Font_Position.push_back({ fStartX + FBOX_SIZE, fStartY - OPTION_HEIGHT * 0.5f + (vBounds.y + vBounds.w) * 0.5f });

		if (m_iSelectedIndex == i)
		{

			Push_Rect(fStartX, fStartY, 
				(vSize.x + FBOX_SIZE * 3.f) * m_fOptionPopUpScale, OPTION_HEIGHT * m_fOptionPopUpScale,
				COLOR_SELECT, OPTION_RADIUS);

			fStartX += FBOX_SIZE * 0.5f;
			if (m_Options.size() > 1)
			{
				// 점 중심 = 행 세로 가운데
				f32_t fDotCX = fStartX + CIRCLE_SIZE * 0.5f;
				f32_t fDotCY = fStartY - OPTION_HEIGHT * 0.5f;

				// 점 (중심 기준으로 left/top 계산)
				Push_Rect(fDotCX - CIRCLE_SIZE * 0.5f, fDotCY + CIRCLE_SIZE * 0.5f,
					CIRCLE_SIZE, CIRCLE_SIZE, COLOR_WHITE, CIRCLE_SIZE * 0.5f);

				// 화살표: 점 중심에서 위/아래로 fGap 만큼 떨어진 곳에 중심
				f32_t fGap = ARROW_GAP + m_fArrow_OffsetY;
				Push_Icon(fDotCX - ARROW_SIZE * 0.5f, fDotCY + fGap + ARROW_SIZE * 0.5f, ARROW_SIZE, ARROW_SIZE, 0);  // 위
				Push_Icon(fDotCX - ARROW_SIZE * 0.5f, fDotCY - fGap + ARROW_SIZE * 0.5f, ARROW_SIZE, ARROW_SIZE, 1);  // 아래
			}
			
			// F_BOX : 옵션 칸의 세로 가운데
			f32_t fFBoxTop = fStartY - (OPTION_HEIGHT - FBOX_SIZE) * 0.5f;
			Push_Rect(fStartX += FBOX_SIZE + vSize.x, fFBoxTop,
				FBOX_SIZE, FBOX_SIZE, COLOR_WHITE, FBOX_RADIUS);

			// "F" 글자 : F_BOX 정가운데
			float4_t vFBounds = CGameInstance::Get().Measure_FontBounds(TEXT("Font_12"), TEXT("F"));
			m_fFBox_Position = { fStartX + FBOX_SIZE * 0.5f - (vFBounds.x + vFBounds.z) * 0.5f,
								 fFBoxTop - FBOX_SIZE * 0.5f + (vFBounds.y + vFBounds.w) * 0.5f };

		}
		else
			Push_Rect(fStartX, fStartY,
				vSize.x + FBOX_SIZE * 3.f, OPTION_HEIGHT,
				COLOR_NONSELECT, OPTION_RADIUS);
	}
	
}


HRESULT CSelectOption::Ready_Components()
{
	if (FAILED(__super::Add_Component(ETOUI(LEVEL::STATIC), Proto::Texture_SelectOptionArrow,
		TEXT("Com_IconTex"), m_pTexCom)))
		return E_FAIL;

	if (FAILED(__super::Add_Component(ETOUI(LEVEL::STATIC), Proto::VS_UI,
		TEXT("Com_VS"), m_pVSCom)))
		return E_FAIL;

	if (FAILED(__super::Add_Component(ETOUI(LEVEL::STATIC), Proto::PS_UI,
		TEXT("Com_PS"), m_pPSCom)))
		return E_FAIL;

	return S_OK;
}

HRESULT CSelectOption::Ready_InstanceBuffer()
{
	D3D11_BUFFER_DESC desc{};
	desc.ByteWidth = sizeof(VTXUI_INSTANCE) * m_iMaxInstance;
	desc.Usage = D3D11_USAGE_DYNAMIC;
	desc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
	desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
	if (FAILED(m_pDevice->CreateBuffer(&desc, nullptr, &m_pInstanceVB)))
		return E_FAIL;
	m_Instances.reserve(m_iMaxInstance);
	return S_OK;
}

void CSelectOption::Push_Rect(f32_t fLeft, f32_t fTop, f32_t fWidth, f32_t fHeight, float4_t vColor, f32_t fRadius, f32_t fBorder)
{
	// 좌상단과 우하단을 각각 정수 픽셀로 반올림 (1px 테두리가 픽셀 사이에 끼지 않게)
	f32_t fSnapLeft = floorf(fLeft + 0.5f);
	f32_t fSnapTop = floorf(fTop + 0.5f);
	f32_t fSnapRight = floorf(fLeft + fWidth + 0.5f);
	f32_t fSnapBottom = floorf(fTop - fHeight + 0.5f);	// 직교 공간은 y 위쪽 -> 아래 변 = 위 변 - 높이

	m_Instances.push_back({ { fSnapLeft, fSnapTop, fSnapRight - fSnapLeft, fSnapTop - fSnapBottom },
							vColor, { fRadius, fBorder, 0.f, 0.f }, { 0.f, 0.f, 1.f, 1.f } });
}
void CSelectOption::Push_Bar(f32_t fLeft, f32_t fTop, f32_t fWidth, f32_t fHeight, f32_t fRatio, float4_t vBgColor, float4_t vFillColor, f32_t fRadius)
{
	fRatio = max(0.f, min(1.f, fRatio));
	Push_Rect(fLeft, fTop, fWidth, fHeight, vBgColor, fRadius);
	if (fRatio > 0.f)
		Push_Rect(fLeft, fTop, fWidth * fRatio, fHeight, vFillColor, fRadius);
}
	
void CSelectOption::Push_Icon(f32_t fLeft, f32_t fTop, f32_t fWidth, f32_t fHeight, int32_t iIconIndex, f32_t fAlpha)
{
	f32_t fSnapLeft = floorf(fLeft + 0.5f);
	f32_t fSnapTop = floorf(fTop + 0.5f);
	f32_t fSnapRight = floorf(fLeft + fWidth + 0.5f);
	f32_t fSnapBottom = floorf(fTop - fHeight + 0.5f);	// 직교 공간은 y 위쪽 -> 아래 변 = 위 변 - 높이

	m_Instances.push_back({ { fSnapLeft, fSnapTop, fSnapRight - fSnapLeft, fSnapTop - fSnapBottom },
							{ 1.f, 1.f, 1.f, fAlpha }, { 0.f, 0.f, 1.f, (f32_t)iIconIndex }, { 0.f, 0.f, 1.f, 1.f } });
}


shared_ptr<CSelectOption> CSelectOption::Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
{
	auto pInstance = shared_ptr<CSelectOption>(new CSelectOption(pDevice, pContext));
	if (FAILED(pInstance->Initialize_Prototype()))
	{
		MSG_BOX("Create Failed : SelectOption");
		pInstance.reset();
	}
	return pInstance;
}

shared_ptr<CPrototype> CSelectOption::Clone(void* pArg)
{
	auto pInstance = shared_ptr<CSelectOption>(new CSelectOption(*this));
	if (FAILED(pInstance->Initialize(pArg)))
	{
		MSG_BOX("Clone Failed : SelectOption");
		pInstance.reset();
	}
	return pInstance;
}


