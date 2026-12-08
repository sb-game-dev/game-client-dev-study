#include "Collider.h"

CCollider::CCollider(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
	:CComponent{ pDevice, pContext }
{
}

HRESULT CCollider::Initialize_Prototype()
{
#ifdef _DEBUG
	m_pBatch = make_shared<PrimitiveBatch<VertexPositionColor>>(m_pContext.Get());
	m_pShader = make_shared<BasicEffect>(m_pDevice.Get());

	m_pShader->SetVertexColorEnabled(true);
	const void* pShaderByteCode = { nullptr };
	size_t      iShaderByteCodeLength = {};
	m_pShader->GetVertexShaderBytecode(&pShaderByteCode, &iShaderByteCodeLength);

	if (FAILED(m_pDevice->CreateInputLayout(VertexPositionColor::InputElements, VertexPositionColor::InputElementCount, pShaderByteCode, iShaderByteCodeLength, &m_pInputLayout)))
		return E_FAIL;
#endif
	return S_OK;
}

HRESULT CCollider::Initialize(void* pArg)
{
	return S_OK;
}
