#include "Cube_Collider.h"
#include "GameObject.h"
CCube_Collider::CCube_Collider(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
	:CCollider{ pDevice, pContext }
{
}

HRESULT CCube_Collider::Initialize_Prototype()
{
	if (FAILED(__super::Initialize_Prototype()))
		return E_FAIL;
	m_eColliderType = COLLIDER_TYPE::CUBE;
	m_BoundingBox.Extents = { 1.f,1.f,1.f };
	return S_OK;
}

HRESULT CCube_Collider::Initialize(void* pArg)
{
	if (FAILED(__super::Initialize(pArg)))
		return E_FAIL;
	return S_OK;
}

void CCube_Collider::Update_Info()
{
	auto pOwner = m_pOwner.lock();
	if (nullptr != pOwner) {
		matrix_t matWorld = pOwner->Get_ColliderMatrix();
		vector_t vScale, vRotQuat, vTrans;
		XMMatrixDecompose(&vScale, &vRotQuat, &vTrans, matWorld);

		XMStoreFloat3(&m_BoundingBox.Extents, XMLoadFloat3(&m_vScale) * vScale);

		vector_t vOffset = XMVector3Rotate(XMLoadFloat3(&m_vOffset) * vScale, vRotQuat);

		XMStoreFloat3(&m_BoundingBox.Center, vTrans + vOffset);

		XMStoreFloat4(&m_BoundingBox.Orientation, vRotQuat);
	}
}

BoundingOrientedBox& CCube_Collider::Get_Info()
{
	return m_BoundingBox;
}

void CCube_Collider::Render_Collider(float4_t vColor)
{
	m_pShader->SetWorld(XMMatrixIdentity());
	m_pShader->SetView(CGameInstance::Get().Get_Perspective_Transform(D3DTS::VIEW));
	m_pShader->SetProjection(CGameInstance::Get().Get_Perspective_Transform(D3DTS::PROJ));


	m_pShader->Apply(m_pContext.Get());
	m_pContext->IASetInputLayout(m_pInputLayout.Get());
	m_pBatch->Begin();

	DX::Draw(m_pBatch.get(), m_BoundingBox, XMLoadFloat4(&vColor));

	m_pBatch->End();
}

void CCube_Collider::Set_OBBSize(BoundingBox Box_AABB)
{
	BoundingOrientedBox::CreateFromBoundingBox(m_BoundingBox, Box_AABB);
	m_vScale = m_BoundingBox.Extents;
}

shared_ptr<CCube_Collider> CCube_Collider::Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
{
	auto pInstance = shared_ptr<CCube_Collider>(new CCube_Collider(pDevice, pContext));

	if (FAILED(pInstance->Initialize_Prototype()))
	{
		MSG_BOX("Clone Failed : CCube_Collider");
		pInstance.reset();
	}
	return pInstance;
}


shared_ptr<CPrototype> CCube_Collider::Clone(void* pArg)
{
	auto pInstance = shared_ptr<CPrototype>(new CCube_Collider(*this));

	if (FAILED(pInstance->Initialize(pArg)))
	{
		MSG_BOX("Clone Failed : CCube_Collider");
		pInstance.reset();
	}
	return pInstance;
}


