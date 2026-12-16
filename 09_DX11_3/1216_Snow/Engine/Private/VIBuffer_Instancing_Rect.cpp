#include "VIBuffer_Instancing_Rect.h"
#include "GameInstance.h"

CVIBuffer_Instancing_Rect::CVIBuffer_Instancing_Rect(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
    : CVIBuffer_Instancing{ pDevice, pContext }
{
}

HRESULT CVIBuffer_Instancing_Rect::Initialize_Prototype(const INSTANCING_DESC* pArg)
{
    auto        pDesc = static_cast<const CVIBuffer_Instancing_Rect::INSTANCING_PARTICLE_DESC*>(pArg);

    
#pragma region DATA
    m_isLoop = pDesc->isLoop;
    m_iNumVertexBuffers = 2;
    m_iNumVertices = 4;
    m_iVertexStride = sizeof VTXPOSTEX;
    m_iInstanceStride = sizeof VTXINSTANCE_PARTICLE;
    m_iNumInstances = pDesc->iNumInstances;
    m_iNumIndices = 6;
    m_iIndexStride = 2;
    m_eIndexFormat = DXGI_FORMAT_R16_UINT;
    m_PrimitiveTopology = D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST;

#pragma endregion 

#pragma region VERTEX_BUFFER 
    D3D11_BUFFER_DESC           VertexBufferDesc{};
    VertexBufferDesc.ByteWidth = m_iVertexStride * m_iNumVertices;
    VertexBufferDesc.Usage = D3D11_USAGE_DEFAULT;
    VertexBufferDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    VertexBufferDesc.CPUAccessFlags = 0;
    VertexBufferDesc.MiscFlags = 0;
    VertexBufferDesc.StructureByteStride = m_iVertexStride;

    shared_ptr<VTXPOSTEX[]> pVertices = make_shared<VTXPOSTEX[]>(m_iNumVertices);
    pVertices[0].vPosition = float3_t(-0.5f, 0.5f, 0.f);
    pVertices[0].vTexcoord = float2_t(0.f, 0.f);

    pVertices[1].vPosition = float3_t(0.5f, 0.5f, 0.f);
    pVertices[1].vTexcoord = float2_t(1.f, 0.f);

    pVertices[2].vPosition = float3_t(0.5f, -0.5f, 0.f);
    pVertices[2].vTexcoord = float2_t(1.f, 1.f);

    pVertices[3].vPosition = float3_t(-0.5f, -0.5f, 0.f);
    pVertices[3].vTexcoord = float2_t(0.f, 1.f);

    D3D11_SUBRESOURCE_DATA          VertexInitialData{};
    VertexInitialData.pSysMem = pVertices.get();

    if (FAILED(m_pDevice->CreateBuffer(&VertexBufferDesc, &VertexInitialData, &m_pVB)))
        return E_FAIL;

#pragma endregion 

#pragma region INDEX_BUFFER 

    D3D11_BUFFER_DESC           IndexBufferDesc{};
    IndexBufferDesc.ByteWidth = m_iIndexStride * m_iNumIndices;
    IndexBufferDesc.Usage = D3D11_USAGE_DEFAULT;
    IndexBufferDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;
    IndexBufferDesc.CPUAccessFlags = 0;
    IndexBufferDesc.MiscFlags = 0;
    IndexBufferDesc.StructureByteStride = m_iIndexStride;

    shared_ptr<uint16_t[]>  pIndices = make_shared<uint16_t[]>(m_iNumIndices);
    pIndices[0] = 0;
    pIndices[1] = 1;
    pIndices[2] = 2;

    pIndices[3] = 0;
    pIndices[4] = 2;
    pIndices[5] = 3;

    D3D11_SUBRESOURCE_DATA          IndexInitialData{};
    IndexInitialData.pSysMem = pIndices.get();

    if (FAILED(m_pDevice->CreateBuffer(&IndexBufferDesc, &IndexInitialData, &m_pIB)))
        return E_FAIL;
#pragma endregion 

#pragma region INSTANCE_BUFFER 
    D3D11_BUFFER_DESC           InstanceBufferDesc{};
    InstanceBufferDesc.ByteWidth = m_iInstanceStride * m_iNumInstances;
    InstanceBufferDesc.Usage = D3D11_USAGE_DYNAMIC;
    InstanceBufferDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    InstanceBufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    InstanceBufferDesc.MiscFlags = 0;
    InstanceBufferDesc.StructureByteStride = m_iVertexStride;

    m_pInstanceVertices = make_shared<VTXINSTANCE_PARTICLE[]>(m_iNumInstances);
    m_pSpeeds = make_shared<f32_t[]>(m_iNumInstances);

    for (uint32_t i = 0; i < m_iNumInstances; i++)
    {
        f32_t       fSize = CGameInstance::Get().Random(pDesc->vSize.x, pDesc->vSize.y);
        m_pSpeeds[i] = CGameInstance::Get().Random(pDesc->vSpeed.x, pDesc->vSpeed.y);

        m_pInstanceVertices[i].vRight = float4_t(fSize, 0.f, 0.f, 0.f);
        m_pInstanceVertices[i].vUp = float4_t(0.f, fSize, 0.f, 0.f);
        m_pInstanceVertices[i].vLook = float4_t(0.f, 0.f, fSize, 0.f);
        m_pInstanceVertices[i].vTranslation = float4_t(
            CGameInstance::Get().Random(pDesc->vCenter.x - pDesc->vRange.x * 0.5f, pDesc->vCenter.x + pDesc->vRange.x * 0.5f), 
            CGameInstance::Get().Random(pDesc->vCenter.y - pDesc->vRange.y * 0.5f, pDesc->vCenter.y + pDesc->vRange.y * 0.5f),
            CGameInstance::Get().Random(pDesc->vCenter.z - pDesc->vRange.z * 0.5f, pDesc->vCenter.z + pDesc->vRange.z * 0.5f),
            1.f );
        m_pInstanceVertices[i].vLifeTime = float2_t(
            CGameInstance::Get().Random(pDesc->vLifeTime.x, pDesc->vLifeTime.y),
            0.f
        );
    }    

    D3D11_SUBRESOURCE_DATA          InstanceInitialData{};
    InstanceInitialData.pSysMem = m_pInstanceVertices.get();

    if (FAILED(m_pDevice->CreateBuffer(&InstanceBufferDesc, &InstanceInitialData, &m_pVBInstance)))
        return E_FAIL;

#pragma endregion 

    return S_OK;
}

HRESULT CVIBuffer_Instancing_Rect::Initialize(void* pArg)
{
    return S_OK;
}

void CVIBuffer_Instancing_Rect::Drop(f32_t fTimeDelta)
{
    D3D11_MAPPED_SUBRESOURCE        MappedSubResource{};

    m_pContext->Map(m_pVBInstance.Get(), 0, D3D11_MAP_WRITE_NO_OVERWRITE, 0, &MappedSubResource);

    auto    pInstanceVertices = static_cast<VTXINSTANCE_PARTICLE*>(MappedSubResource.pData);

    for (uint32_t i = 0; i < m_iNumInstances; i++)
    {
        pInstanceVertices[i].vTranslation.y -= m_pSpeeds[i] * fTimeDelta;
        pInstanceVertices[i].vLifeTime.y += fTimeDelta;

        if (true == m_isLoop && 
            pInstanceVertices[i].vLifeTime.y >= pInstanceVertices[i].vLifeTime.x)
        {
            pInstanceVertices[i].vTranslation.y = m_pInstanceVertices[i].vTranslation.y;
            pInstanceVertices[i].vLifeTime.y = 0.f;
        }
    }

    m_pContext->Unmap(m_pVBInstance.Get(), 0);
}

shared_ptr<CVIBuffer_Instancing_Rect> CVIBuffer_Instancing_Rect::Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext, const INSTANCING_DESC* pArg)
{
    auto pInstance = shared_ptr<CVIBuffer_Instancing_Rect>(new CVIBuffer_Instancing_Rect(pDevice, pContext));

    if (FAILED(pInstance->Initialize_Prototype(pArg)))
    {
        MSG_BOX("Failed to Created : CVIBuffer_Instancing_Rect");
        pInstance.reset();
    }

    return pInstance;
}

shared_ptr<CPrototype> CVIBuffer_Instancing_Rect::Clone(void* pArg)
{
    auto pInstance = shared_ptr<CVIBuffer_Instancing_Rect>(new CVIBuffer_Instancing_Rect(*this));

    if (FAILED(pInstance->Initialize(pArg)))
    {
        MSG_BOX("Failed to Cloned : CVIBuffer_Instancing_Rect");
        pInstance.reset();
    }

    return pInstance;
}
