#include "GameInstance.h"
#include "Camera.h"
#include "GameObject.h"


CGameObject::CGameObject(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
	: CPrototype{pDevice, pContext}
{
}

HRESULT CGameObject::Initialize_Prototype()
{
	return S_OK;
}
HRESULT CGameObject::Initialize(void* pArg)
{

	m_pTransformCom = CTransform::Create(m_pDevice, m_pContext);
	if (nullptr == m_pTransformCom)
		return E_FAIL;

	if (FAILED(m_pTransformCom->Initialize(pArg)))
		return E_FAIL;

	m_Components.emplace(g_strTransformComTag, m_pTransformCom);
	m_pTransformCom->Set_Owner(static_pointer_cast<CGameObject>(shared_from_this()));

	if (nullptr == pArg)
		return S_OK;


	return S_OK;
}
void CGameObject::Priority_Update(f32_t fDeltaTime)
{
}
void CGameObject::Update(f32_t fDeltaTime)
{
}
void CGameObject::Late_Update(f32_t fDeltaTime)
{
}
HRESULT	CGameObject::Render()
{
	return S_OK;
}


void CGameObject::Compute_ViewZ()
{
	matrix_t matView = CGameInstance::Get().Get_Perspective_Transform(D3DTS::VIEW);

	XMVECTOR viewPos= m_pTransformCom->Get_State(STATE::POSITION);

	viewPos = XMVector3TransformCoord(viewPos, matView);
	m_fViewZ = XMVectorGetZ(viewPos);
}

bool_t CGameObject::Is_InFrustum()
{
	if (auto pBuffer = dynamic_pointer_cast<CVIBuffer>(Find_Component(L"Com_Buffer")))
	{
		if (false == pBuffer->IsUseCulling())
			return true;
		return Is_BoxInFrustum(pBuffer->GetBoundinBox(), m_pTransformCom->Get_World());
	}

	if (auto pModel = dynamic_pointer_cast<CModel>(Find_Component(L"Com_Model")))
	{
		if (false == pModel->IsUseCulling())
			return true;
		return Is_BoxInFrustum(pModel->GetBoundingBox(), m_pTransformCom->Get_World());
	}

	return true;
}

bool_t CGameObject::Is_BoxInFrustum(const BoundingBox& tLocalBox, const matrix_t& matWorld)
{
	auto pCam = CGameInstance::Get().Get_MainCamera();
	const matrix_t matInvView = CGameInstance::Get().Get_Perspective_Transform_Inverse(D3DTS::VIEW);

	// 절두체: 뷰 공간 -> 월드
	BoundingFrustum tWorldFrustum;
	pCam->Get_ViewFrustum().Transform(tWorldFrustum, matInvView);

	// 박스: 로컬 -> 월드 (꼭짓점 8개를 변환해서 감싸는 AABB. 비균등 스케일도 된다)
	BoundingBox tWorldBox;
	tLocalBox.Transform(tWorldBox, matWorld);

	return tWorldBox.Intersects(tWorldFrustum);
}

bool_t CGameObject::Is_BoxInFrustum(const BoundingBox& tLocalBox, const matrix_t& matWorld, const BoundingFrustum& tWorldFrustum)
{
	// 박스: 로컬 -> 월드 (꼭짓점 8개를 변환해서 감싸는 AABB. 비균등 스케일도 된다)
	BoundingBox tWorldBox;
	tLocalBox.Transform(tWorldBox, matWorld);

	return tWorldBox.Intersects(tWorldFrustum);
}
shared_ptr<CComponent> CGameObject::Find_Component(const wstring_t& strComponentTag)
{
	auto iter = m_Components.find(strComponentTag);
	if (iter == m_Components.end())
		return nullptr;

	return iter->second;
}
