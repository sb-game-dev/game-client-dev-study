#include "StaticProp_Instance.h"

CStaticProp_Instance::CStaticProp_Instance(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
	:CGameObject{pDevice,pContext}
{
}

HRESULT CStaticProp_Instance::Initialize_Prototype()
{
	return __super::Initialize_Prototype();
}

HRESULT CStaticProp_Instance::Initialize(void* pArg)
{
	if (nullptr == pArg)
		return E_FAIL;
	if(FAILED(__super::Initialize(pArg)))
		return E_FAIL;

	auto pDesc = static_cast<STATICPROP_INSTANCE_DESC*>(pArg);
	m_WorldMats = move(pDesc->WorldMats);
	if (m_WorldMats.empty())
		return E_FAIL;
	
	if (FAILED(Ready_Components(pDesc->iLevelIndex, pDesc->strModelPath)))
		return E_FAIL;

	if (FAILED(Ready_InstanceBuffer()))
		return E_FAIL;

	return S_OK;
}

void CStaticProp_Instance::Late_Update(f32_t fDeltaTime)
{
	__super::Late_Update(fDeltaTime);
	Cull_Instances();
	if (m_iVisibleCnt > 0)
		CGameInstance::Get().Add_RenderGroup(RENDERID::NONALPHA, dynamic_pointer_cast<CGameObject>(shared_from_this()));
}

HRESULT CStaticProp_Instance::Render()
{
	if (FAILED(m_pVS->Begin()))
		return E_FAIL;
	if (FAILED(m_pPS->Begin()))
		return E_FAIL;

	const uint32_t iNumMeshes = m_pModelCom->Get_NumMeshes();
	for (uint32_t i = 0; i < iNumMeshes; ++i)
	{
		if (FAILED(m_pModelCom->Bind_Material(i, ModelFile::TEXTURE_TYPE::DIFFUSE, 0, 0)))
			return E_FAIL;
		if (FAILED(m_pModelCom->Render_Instanced(i, m_pInstanceVB.Get(), sizeof(float4x4_t), m_iVisibleCnt)))
			return E_FAIL;
	}
	return S_OK;
}

HRESULT CStaticProp_Instance::Ready_Components(uint32_t iLevelIndex, const wstring_t& strModelPath)
{
	if(FAILED(__super::Add_Component(iLevelIndex,Normalize_AssetPath(strModelPath),TEXT("Com_Model"),m_pModelCom)))
		return E_FAIL;
	if (FAILED(__super::Add_Component(0, L"Prototype_Component_VS_MODEL_INSTANCE", TEXT("Com_VS"), m_pVS)))
		return E_FAIL;
	if (FAILED(__super::Add_Component(0, L"Prototype_Component_PS_MODEL", TEXT("Com_PS"), m_pPS)))
		return E_FAIL;
	return S_OK;
}

HRESULT CStaticProp_Instance::Ready_InstanceBuffer()
{
	D3D11_BUFFER_DESC Desc = {};
	Desc.ByteWidth		= static_cast<uint32_t>(sizeof(float4x4_t) * m_WorldMats.size());
	Desc.Usage			= D3D11_USAGE_DYNAMIC;
	Desc.BindFlags		= D3D11_BIND_VERTEX_BUFFER;
	Desc.CPUAccessFlags	= D3D11_CPU_ACCESS_WRITE;
	return m_pDevice->CreateBuffer(&Desc, nullptr, &m_pInstanceVB);
}

void CStaticProp_Instance::Cull_Instances()
{
	D3D11_MAPPED_SUBRESOURCE tMapped = {};
	if (FAILED(m_pContext->Map(m_pInstanceVB.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &tMapped)))
		return;

	vector_t vCamPos = CGameInstance::Get().Get_CamPosition();

	m_iVisibleCnt = 0;

	const BoundingFrustum tWorldFrustum = CGameInstance::Get().Get_CamFrustum();      // 카메라 절두체 가져오기

	const BoundingBox     tLocalBox = m_pModelCom->GetBoundingBox();
	
	auto pDst = reinterpret_cast<float4x4_t*>(tMapped.pData);
	for (const auto& WorldMat : m_WorldMats)
	{
		const matrix_t matWorld = XMLoadFloat4x4(&WorldMat);
		if (XMVectorGetX(XMVector3LengthSq(matWorld.r[3] - vCamPos)) > 100.f * 100.f)
			continue;
		if (false == Is_BoxInFrustum(tLocalBox, matWorld, tWorldFrustum))
			continue;
		pDst[m_iVisibleCnt++] = WorldMat;	//pDst[i]는 *(pDst + i)와 같음
	}
	m_pContext->Unmap(m_pInstanceVB.Get(), 0);
}

shared_ptr<CStaticProp_Instance> CStaticProp_Instance::Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext, STATICPROP_INSTANCE_DESC& Desc)
{
	auto pInstance = shared_ptr<CStaticProp_Instance>(new CStaticProp_Instance(pDevice, pContext));
	if (FAILED(pInstance->Initialize_Prototype()) || FAILED(pInstance->Initialize(&Desc)))
	{
		MSG_BOX("Failed to Created : CStaticProp_Instance");
		pInstance.reset();
	}
	return pInstance;
}

shared_ptr<CPrototype> CStaticProp_Instance::Clone(void* pArg)
{
	return nullptr;
}
