#include "VIBuffer_Instancing_Point.h"
#include "GameInstance.h"

CVIBuffer_Instancing_Point::CVIBuffer_Instancing_Point(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
    : CVIBuffer_Instancing{ pDevice, pContext }
{
}

HRESULT CVIBuffer_Instancing_Point::Initialize_Prototype(const INSTANCING_DESC* pArg)
{
    auto        pDesc = static_cast<const CVIBuffer_Instancing_Point::INSTANCING_PARTICLE_DESC*>(pArg);

    
#pragma region DATA
    m_vPivot = pDesc->vPivot;
    m_isLoop = pDesc->isLoop;
    m_iNumVertexBuffers = 2;
    m_iNumVertices = 1;
    m_iVertexStride = sizeof VTXPOS;
    m_iInstanceStride = sizeof VTXINSTANCE_PARTICLE;
    m_iNumInstances = pDesc->iNumInstances;
    m_iNumIndices = 0;
    m_iIndexStride = 0;
    m_eIndexFormat = DXGI_FORMAT_R16_UINT;
    m_PrimitiveTopology = D3D11_PRIMITIVE_TOPOLOGY_POINTLIST;

#pragma endregion 

#pragma region VERTEX_BUFFER 
    D3D11_BUFFER_DESC           VertexBufferDesc{};
    VertexBufferDesc.ByteWidth = m_iVertexStride * m_iNumVertices;
    VertexBufferDesc.Usage = D3D11_USAGE_DEFAULT;
    VertexBufferDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    VertexBufferDesc.CPUAccessFlags = 0;
    VertexBufferDesc.MiscFlags = 0;
    VertexBufferDesc.StructureByteStride = m_iVertexStride;

    shared_ptr<VTXPOS[]> pVertices = make_shared<VTXPOS[]>(m_iNumVertices);

    D3D11_SUBRESOURCE_DATA          VertexInitialData{};
    VertexInitialData.pSysMem = pVertices.get();

    if (FAILED(m_pDevice->CreateBuffer(&VertexBufferDesc, &VertexInitialData, &m_pVB)))
        return E_FAIL;

#pragma endregion 

#pragma region INDEX_BUFFER 

 
#pragma endregion 

#pragma region INSTANCE_BUFFER 

    m_InstanceBufferDesc.ByteWidth = m_iInstanceStride * m_iNumInstances;
    m_InstanceBufferDesc.Usage = D3D11_USAGE_DYNAMIC;
    m_InstanceBufferDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    m_InstanceBufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    m_InstanceBufferDesc.MiscFlags = 0;
    m_InstanceBufferDesc.StructureByteStride = m_iVertexStride;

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

  

#pragma endregion 

    return S_OK;
}

HRESULT CVIBuffer_Instancing_Point::Initialize(void* pArg)
{
    D3D11_SUBRESOURCE_DATA          InstanceInitialData{};
    InstanceInitialData.pSysMem = m_pInstanceVertices.get();

    if (FAILED(m_pDevice->CreateBuffer(&m_InstanceBufferDesc, &InstanceInitialData, &m_pVBInstance)))
        return E_FAIL;

    return S_OK;
}

HRESULT CVIBuffer_Instancing_Point::Bind_Resources()
{
    ID3D11Buffer* pVertexBuffers[] = {
    m_pVB.Get(),
    m_pVBInstance.Get(),
    };

    uint32_t	iVertexStrides[] = {
        m_iVertexStride,
        m_iInstanceStride,
    };

    uint32_t	iOffsets[] = {
        0,
        0,
    };

    m_pContext->IASetVertexBuffers(0, m_iNumVertexBuffers, pVertexBuffers, iVertexStrides, iOffsets);    
    m_pContext->IASetPrimitiveTopology(m_PrimitiveTopology);

    return S_OK;
}

HRESULT CVIBuffer_Instancing_Point::Render()
{
    m_pContext->DrawInstanced(m_iNumVertices, m_iNumInstances, 0, 0);

    return S_OK;
}

void CVIBuffer_Instancing_Point::Drop(f32_t fTimeDelta)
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

void CVIBuffer_Instancing_Point::Explosion(f32_t fTimeDelta)
{
    D3D11_MAPPED_SUBRESOURCE        MappedSubResource{};

    m_pContext->Map(m_pVBInstance.Get(), 0, D3D11_MAP_WRITE_NO_OVERWRITE, 0, &MappedSubResource);

    auto    pInstanceVertices = static_cast<VTXINSTANCE_PARTICLE*>(MappedSubResource.pData);

    for (uint32_t i = 0; i < m_iNumInstances; i++)
    {
        vector_t        vMoveDir = XMVectorSetW(XMLoadFloat4(&pInstanceVertices[i].vTranslation) - XMLoadFloat3(&m_vPivot), 0.f);
        XMStoreFloat4(&pInstanceVertices[i].vTranslation,
            XMLoadFloat4(&pInstanceVertices[i].vTranslation) + XMVector3Normalize(vMoveDir) * m_pSpeeds[i] * fTimeDelta);
        pInstanceVertices[i].vLifeTime.y += fTimeDelta;

        if (true == m_isLoop &&
            pInstanceVertices[i].vLifeTime.y >= pInstanceVertices[i].vLifeTime.x)
        {
            pInstanceVertices[i].vTranslation = m_pInstanceVertices[i].vTranslation;
            pInstanceVertices[i].vLifeTime.y = 0.f;
        }
    }

    m_pContext->Unmap(m_pVBInstance.Get(), 0);
}

shared_ptr<CVIBuffer_Instancing_Point> CVIBuffer_Instancing_Point::Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext, const INSTANCING_DESC* pArg)
{
    auto pInstance = shared_ptr<CVIBuffer_Instancing_Point>(new CVIBuffer_Instancing_Point(pDevice, pContext));

    if (FAILED(pInstance->Initialize_Prototype(pArg)))
    {
        MSG_BOX("Failed to Created : CVIBuffer_Instancing_Point");
        pInstance.reset();
    }

    return pInstance;
}

shared_ptr<CPrototype> CVIBuffer_Instancing_Point::Clone(void* pArg)
{
    auto pInstance = shared_ptr<CVIBuffer_Instancing_Point>(new CVIBuffer_Instancing_Point(*this));

    if (FAILED(pInstance->Initialize(pArg)))
    {
        MSG_BOX("Failed to Cloned : CVIBuffer_Instancing_Point");
        pInstance.reset();
    }

    return pInstance;
}