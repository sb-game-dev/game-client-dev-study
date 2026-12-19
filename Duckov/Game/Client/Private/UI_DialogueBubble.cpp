#include "UI_DialogueBubble.h"
#include "Inven.h"
#include "Player.h"
using namespace UI_DialogueBubble;


CUI_DialogueBubble::CUI_DialogueBubble(ComPtr<ID3D11Device>pDevice, ComPtr<ID3D11DeviceContext>pContext)
	: CPartObject{ pDevice,pContext }
{

}


HRESULT CUI_DialogueBubble::Initialize_Prototype()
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

HRESULT CUI_DialogueBubble::Initialize(void* pArg)
{
	if (FAILED(__super::Initialize(pArg)))
		return E_FAIL;

	if (nullptr != pArg)
	{
		auto pDesc = static_cast<UIDIALOGUEBUBBLE_DESC*>(pArg);
	}

	if (FAILED(Ready_Components()))
		return E_FAIL;
	if (FAILED(Ready_InstanceBuffer()))
		return E_FAIL;

	auto pInven = m_pInven.lock();
	if (nullptr == pInven)
	{
		pInven = dynamic_pointer_cast<CInven>(CGameInstance::Get().Find_GameObject(ETOUI(LEVEL::STATIC), L"Layer_Static", GO::Inven));
		if (nullptr == pInven)
			return E_FAIL;
		m_pInven = pInven;
	}

	return S_OK;
}

void CUI_DialogueBubble::Priority_Update(f32_t fDeltaTime)
{
	__super::Priority_Update(fDeltaTime);

	m_fDialogeTimer = max(0.f, m_fDialogeTimer - fDeltaTime);

}

void CUI_DialogueBubble::Update(f32_t fDeltaTime)
{
	__super::Update(fDeltaTime);
}

void CUI_DialogueBubble::Late_Update(f32_t fDeltaTime)
{
	__super::Late_Update(fDeltaTime);
	
	if (m_fDialogeTimer <= 0.f)
		return;

	auto pInven = m_pInven.lock();
	if (nullptr == pInven)
		return;
	
	if (!pInven->Is_Open())
		CGameInstance::Get().Add_RenderGroup(RENDERID::ALPHA_UI, dynamic_pointer_cast<CGameObject>(shared_from_this()));
}

HRESULT CUI_DialogueBubble::Render()
{
	//---------------- 인스턴스 버퍼 준비 ----------------//
	Build_Instances();

	//---------------- 바 UI 그리기 ----------------//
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

	if (FAILED(m_pTextureCom->Bind_Pixel_ShaderResource(7, 0)))
		return E_FAIL;

	m_pContext->DrawIndexedInstanced(m_iIndexCnt, iCount, 0, 0, 0);

	return S_OK;
}


void CUI_DialogueBubble::Build_Instances()
{
	// 인스턴스 초기화
	m_Instances.clear();

	auto pParent = m_pParent.lock();
	if (pParent)
	{
		vector_t vHead = m_pParentTransformCom->Get_State(STATE::POSITION)
			+ XMVectorSet(0.f, 4.f, 0.f, 0.f);
		auto matPlayerWorld = m_pParentTransformCom->Get_World();

		matrix_t matVP = CGameInstance::Get().Get_Perspective_Transform(D3DTS::VIEW) * CGameInstance::Get().Get_Perspective_Transform(D3DTS::PROJ);
		vector_t vNDC = XMVector3TransformCoord(vHead, matVP);

		f32_t x = XMVectorGetX(vNDC) * g_iWinSizeX * 0.5f;
		f32_t y = XMVectorGetY(vNDC) * g_iWinSizeY * 0.5f;

		Push_Icon(x - WIDTH * 0.5f, y + HEIGHT * 0.5f, WIDTH, HEIGHT, ETOUI(m_eDialogueState), { 1.f,1.f,1.f,1.f });
	}
}

void CUI_DialogueBubble::Push_Icon(f32_t fLeft, f32_t fTop, f32_t fWidth, f32_t fHeight, int32_t iIcon, float4_t vColor)
{
	f32_t fSnapLeft = floorf(fLeft + 0.5f);
	f32_t fSnapTop = floorf(fTop + 0.5f);
	f32_t fSnapRight = floorf(fLeft + fWidth + 0.5f);
	f32_t fSnapBottom = floorf(fTop - fHeight + 0.5f);

	m_Instances.push_back({ { fSnapLeft, fSnapTop, fSnapRight - fSnapLeft, fSnapTop - fSnapBottom },
							vColor, { 0.f, 0.f, 8.f, (f32_t)iIcon }, { 0.f, 0.f, 1.f, 1.f } });
}

HRESULT CUI_DialogueBubble::Ready_Components()
{
	if (FAILED(__super::Add_Component(ETOUI(LEVEL::STATIC), Proto::Texture_DialogueBubble,
		TEXT("Com_Texture"), m_pTextureCom)))
		return E_FAIL;

	if (FAILED(__super::Add_Component(ETOUI(LEVEL::STATIC), Proto::VS_UI,
		TEXT("Com_VS"), m_pVSCom)))
		return E_FAIL;

	if (FAILED(__super::Add_Component(ETOUI(LEVEL::STATIC), Proto::PS_UI,
		TEXT("Com_PS"), m_pPSCom)))
		return E_FAIL;
	return S_OK;
}

void CUI_DialogueBubble::Set_DialogeBubbleType(BUBBLE_TYPE eType)
{
	m_eDialogueState = eType;
	m_fDialogeTimer = m_fDialogeMaxTimer;
}

HRESULT CUI_DialogueBubble::Ready_InstanceBuffer()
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

shared_ptr<CUI_DialogueBubble> CUI_DialogueBubble::Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
{
	auto pInstance = shared_ptr<CUI_DialogueBubble>(new CUI_DialogueBubble(pDevice, pContext));
	if (FAILED(pInstance->Initialize_Prototype()))
	{
		MSG_BOX("Create Failed : CUI_DialogueBubble");
		pInstance.reset();
	}
	return pInstance;
}

shared_ptr<CPrototype> CUI_DialogueBubble::Clone(void* pArg)
{
	auto pInstance = shared_ptr<CUI_DialogueBubble>(new CUI_DialogueBubble(*this));
	if (FAILED(pInstance->Initialize(pArg)))
	{
		MSG_BOX("Clone Failed : CUI_DialogueBubble");
		pInstance.reset();
	}
	return pInstance;
}


