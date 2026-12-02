#include "VIBuffer_Cell.h"

CVIBuffer_Cell::CVIBuffer_Cell(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
    :CVIBuffer{ pDevice,pContext }
{
}

HRESULT CVIBuffer_Cell::Initialize_Prototype(float3_t* pPoints, float4_t vColor)
{
#pragma region DATA
    m_iNumVertexBuffers = 1;
    m_iNumVertices = 4;
    m_iVertexStride = sizeof(VTXCOL);

    m_iNumIndices = 4;
    m_iIndexStride = 2;
    m_eIndexFormat = DXGI_FORMAT_R16_UINT;

    m_ePrimitiveTopology = D3D11_PRIMITIVE_TOPOLOGY_LINESTRIP;
#pragma endregion

#pragma region VERTEX_BUFFER
    D3D11_BUFFER_DESC   VertexBufferDesc{};
    VertexBufferDesc.ByteWidth = m_iVertexStride * m_iNumVertices;
    VertexBufferDesc.Usage = D3D11_USAGE_DEFAULT;
    VertexBufferDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    VertexBufferDesc.CPUAccessFlags = 0;
    VertexBufferDesc.MiscFlags = 0;
    VertexBufferDesc.StructureByteStride = m_iVertexStride;

    shared_ptr<VTXCOL[]> pVertices = make_shared<VTXCOL[]>(m_iNumVertices);

    pVertices[0].vPosition = pPoints[0];
    pVertices[0].vColor = float4_t(1.f, 0.f, 0.f, 1.f);

    pVertices[1].vPosition = pPoints[1];
    pVertices[1].vColor = float4_t(0.f, 1.f, 0.f, 1.f);

    pVertices[2].vPosition = pPoints[2];
    pVertices[2].vColor = float4_t(0.f, 0.f, 1.f, 1.f);

    D3D11_SUBRESOURCE_DATA VertexInitialData{};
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

    D3D11_SUBRESOURCE_DATA          IndexInitialData{};
    IndexInitialData.pSysMem = pIndices.get();

    if (FAILED(m_pDevice->CreateBuffer(&IndexBufferDesc, &IndexInitialData, &m_pIB)))
        return E_FAIL;
#pragma endregion

#pragma region CullingAABB
    m_bUseCulling = true;
    BoundingBox::CreateFromPoints(m_tLocalBox, m_iNumVertices, &pVertices[0].vPosition, sizeof(VTXCOL));
#pragma endregion

    return S_OK;
}

HRESULT CVIBuffer_Cell::Initialize(void* pArg)
{
    return S_OK;
}

shared_ptr<CVIBuffer_Cell> CVIBuffer_Cell::Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext, float3_t* pPoints, float4_t vColor)
{
    auto pInstance = shared_ptr<CVIBuffer_Cell>(new CVIBuffer_Cell(pDevice, pContext));

    if (FAILED(pInstance->Initialize_Prototype(pPoints, vColor)))
    {
        MSG_BOX("Failed to Created : CVIBuffer_Cell");
        pInstance.reset();
    }

    return pInstance;
}


shared_ptr<CPrototype> CVIBuffer_Cell::Clone(void* pArg)
{
    auto pInstance = shared_ptr<CVIBuffer_Cell>(new CVIBuffer_Cell(*this));

    if (FAILED(pInstance->Initialize(pArg)))
    {
        MSG_BOX("Failed to Cloned : CVIBuffer_Cell");
        pInstance.reset();
    }

    return pInstance;
}
