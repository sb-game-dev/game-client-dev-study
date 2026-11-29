#include "Mesh.h"
#include "Model.h"
#include "Bone.h"
#include "ConstantBuffer.h"

CMesh::CMesh(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
	:CVIBuffer{pDevice, pContext}
{
}

HRESULT CMesh::Initialize_Prototype_NonAnimMesh(FILE* pFile, fmatrix_t PreTransformMatrix)
{
#pragma region DATA
    if (1 != fread(&m_iMaterialIndex, sizeof(uint32_t), 1, pFile) ||
        1 != fread(&m_iVertexStride, sizeof(uint32_t), 1, pFile) ||
        1 != fread(&m_iNumVertices, sizeof(uint32_t), 1, pFile))
        return E_FAIL;

    m_iNumVertexBuffers = 1;
#pragma endregion

#pragma region VERTEX_BUFFER
    shared_ptr<VTXMESH[]> pVertices = make_shared<VTXMESH[]>(m_iNumVertices);

    if (m_iNumVertices != fread(&pVertices[0], sizeof(VTXMESH), m_iNumVertices, pFile))
        return E_FAIL;
    m_Verticies.resize(m_iNumVertices);
    for (uint32_t i = 0; i < m_iNumVertices; ++i)
    {
        XMStoreFloat3(&pVertices[i].vPosition,
            XMVector3TransformCoord(XMLoadFloat3(&pVertices[i].vPosition), PreTransformMatrix));

        m_Verticies[i] = pVertices[i].vPosition;

        XMStoreFloat3(&pVertices[i].vNormal,
            XMVector3TransformNormal(XMLoadFloat3(&pVertices[i].vNormal), PreTransformMatrix));

        XMStoreFloat3(&pVertices[i].vTangent,
            XMVector3TransformNormal(XMLoadFloat3(&pVertices[i].vTangent), PreTransformMatrix));

        XMStoreFloat3(&pVertices[i].vBinormal,
            XMVector3TransformNormal(XMLoadFloat3(&pVertices[i].vBinormal), PreTransformMatrix));
    }

    D3D11_BUFFER_DESC   VertexBufferDesc{};
    VertexBufferDesc.ByteWidth = m_iVertexStride * m_iNumVertices;
    VertexBufferDesc.Usage = D3D11_USAGE_DEFAULT;
    VertexBufferDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    VertexBufferDesc.CPUAccessFlags = 0;
    VertexBufferDesc.MiscFlags = 0;
    VertexBufferDesc.StructureByteStride = m_iVertexStride;

    D3D11_SUBRESOURCE_DATA VertexInitialData{};
    VertexInitialData.pSysMem = pVertices.get();

    if (FAILED(m_pDevice->CreateBuffer(&VertexBufferDesc, &VertexInitialData, &m_pVB)))
        return E_FAIL;

    // AABB 
    m_bUseCulling = true;
    BoundingBox::CreateFromPoints(m_tLocalBox, m_iNumVertices, &pVertices[0].vPosition, sizeof(VTXMESH));

#pragma endregion

#pragma region INDEX_BUFFER
    fread(&m_iNumIndices, sizeof(uint32_t), 1, pFile);
    m_iIndexStride = 4;
    m_eIndexFormat = DXGI_FORMAT_R32_UINT;
    m_ePrimitiveTopology = D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST;

    D3D11_BUFFER_DESC           IndexBufferDesc{};
    IndexBufferDesc.ByteWidth = m_iIndexStride * m_iNumIndices;
    IndexBufferDesc.Usage = D3D11_USAGE_DEFAULT;
    IndexBufferDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;
    IndexBufferDesc.CPUAccessFlags = 0;
    IndexBufferDesc.MiscFlags = 0;
    IndexBufferDesc.StructureByteStride = m_iIndexStride;

    shared_ptr<uint32_t[]>  pIndices = make_shared<uint32_t[]>(m_iNumIndices);
    if (m_iNumIndices != fread(&pIndices[0], sizeof(uint32_t), m_iNumIndices, pFile))
    {
        MSG_BOX("Failed to Read : Indices");
        return E_FAIL;
    }
    
    m_Indices.resize(m_iNumIndices);
    memcpy(m_Indices.data(), &pIndices[0], sizeof(uint32_t) * m_iNumIndices);

    D3D11_SUBRESOURCE_DATA          IndexInitialData{};
    IndexInitialData.pSysMem = pIndices.get();

    if (FAILED(m_pDevice->CreateBuffer(&IndexBufferDesc, &IndexInitialData, &m_pIB)))
        return E_FAIL;
#pragma endregion

    m_pCB = CConstantBuffer::Create(m_pDevice, m_pContext, m_BoneMatrices, sizeof(m_BoneMatrices));
    if (nullptr == m_pCB)
        return E_FAIL;
    return S_OK;
}

HRESULT CMesh::Initialize_Prototype_AnimMesh(FILE* pFile)
{
#pragma region DATA
    if (1 != fread(&m_iMaterialIndex, sizeof(uint32_t), 1, pFile) ||
        1 != fread(&m_iVertexStride, sizeof(uint32_t), 1, pFile) ||
        1 != fread(&m_iNumVertices, sizeof(uint32_t), 1, pFile))
        return E_FAIL;

    m_iNumVertexBuffers = 1;
#pragma endregion

#pragma region VERTEX_BUFFER
    shared_ptr<VTXANIMMESH[]> pVertices = make_shared<VTXANIMMESH[]>(m_iNumVertices);

    if (m_iNumVertices != fread(&pVertices[0], sizeof(VTXANIMMESH), m_iNumVertices, pFile))
        return E_FAIL;

    D3D11_BUFFER_DESC   VertexBufferDesc{};
    VertexBufferDesc.ByteWidth = m_iVertexStride * m_iNumVertices;
    VertexBufferDesc.Usage = D3D11_USAGE_DEFAULT;
    VertexBufferDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    VertexBufferDesc.CPUAccessFlags = 0;
    VertexBufferDesc.MiscFlags = 0;
    VertexBufferDesc.StructureByteStride = m_iVertexStride;

    D3D11_SUBRESOURCE_DATA VertexInitialData{};
    VertexInitialData.pSysMem = pVertices.get();

    if (FAILED(m_pDevice->CreateBuffer(&VertexBufferDesc, &VertexInitialData, &m_pVB)))
        return E_FAIL;


    
    // AABB 
    m_bUseCulling = true;
    BoundingBox::CreateFromPoints(m_tLocalBox, m_iNumVertices, &pVertices[0].vPosition, sizeof(VTXANIMMESH));

#pragma endregion

#pragma region INDEX_BUFFER
    fread(&m_iNumIndices, sizeof(uint32_t), 1, pFile);
    m_iIndexStride = 4;
    m_eIndexFormat = DXGI_FORMAT_R32_UINT;
    m_ePrimitiveTopology = D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST;

    D3D11_BUFFER_DESC           IndexBufferDesc{};
    IndexBufferDesc.ByteWidth = m_iIndexStride * m_iNumIndices;
    IndexBufferDesc.Usage = D3D11_USAGE_DEFAULT;
    IndexBufferDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;
    IndexBufferDesc.CPUAccessFlags = 0;
    IndexBufferDesc.MiscFlags = 0;
    IndexBufferDesc.StructureByteStride = m_iIndexStride;

    shared_ptr<uint32_t[]>  pIndices = make_shared<uint32_t[]>(m_iNumIndices);
    if (m_iNumIndices != fread(&pIndices[0], sizeof(uint32_t), m_iNumIndices, pFile))
    {
        MSG_BOX("Failed to Read : Indices");
        return E_FAIL;
    }

    D3D11_SUBRESOURCE_DATA          IndexInitialData{};
    IndexInitialData.pSysMem = pIndices.get();

    if (FAILED(m_pDevice->CreateBuffer(&IndexBufferDesc, &IndexInitialData, &m_pIB)))
        return E_FAIL;
#pragma endregion

    fread(&m_iNumBones, sizeof(uint32_t), 1, pFile);
    for (uint32_t i = 0; i < m_iNumBones; i++)
    {
        int32_t iBoneIndex = { -1 };
        fread(&iBoneIndex, sizeof(int32_t), 1, pFile);
        m_BoneIndices.push_back(iBoneIndex);

        float4x4_t OffsetMatrix = {};
        fread(&OffsetMatrix, sizeof(float4x4_t), 1, pFile);
        XMStoreFloat4x4(&OffsetMatrix, XMMatrixTranspose(XMLoadFloat4x4(&OffsetMatrix)));
        m_OffsetMatrices.push_back(OffsetMatrix);

    }

    m_pCB = CConstantBuffer::Create(m_pDevice, m_pContext, m_BoneMatrices, sizeof(m_BoneMatrices));
    if (nullptr == m_pCB)
        return E_FAIL;
    return S_OK;
}

HRESULT CMesh::Initialize(void* pArg)
{
	return S_OK;
}

HRESULT CMesh::Render_Instanced(ID3D11Buffer* pInstanceVB, uint32_t iInstanceStride, uint32_t iNumInstances)
{
    ID3D11Buffer*   pVBs[] = { m_pVB.Get(), pInstanceVB };
    uint32_t        iStrides[] = { m_iVertexStride,iInstanceStride };
    uint32_t        iOffsets[] = { 0,0 };

    m_pContext->IASetVertexBuffers(0, 2, pVBs, iStrides, iOffsets);
    m_pContext->IASetIndexBuffer(m_pIB.Get(), m_eIndexFormat, 0);
    m_pContext->IASetPrimitiveTopology(m_ePrimitiveTopology);
    m_pContext->DrawIndexedInstanced(m_iNumIndices, iNumInstances, 0, 0, 0);

    return S_OK;
}

HRESULT CMesh::Bind_BoneMatrix(vector<shared_ptr<class CBone>>& Bones, uint32_t iSlot)
{
    for (uint32_t i = 0; i < m_iNumBones; ++i)
    {
        XMStoreFloat4x4(&m_BoneMatrices[i],
            XMLoadFloat4x4(&m_OffsetMatrices[i]) *
            XMLoadFloat4x4(Bones[m_BoneIndices[i]]->Get_CombinedTransformMatrix()));
    }
    return m_pCB->Bind_Vertex_ShaderResource(iSlot,m_BoneMatrices);
}

bool_t CMesh::Raycast(fvector_t vLocalOrigin, fvector_t vLocalDir, f32_t& fOutDist) const
{
    f32_t fBoxDist = {};
    if (false == m_tLocalBox.Intersects(vLocalOrigin, vLocalDir, fBoxDist))
        return false;

    f32_t fMinDist = D3D11_FLOAT32_MAX;
    bool_t bHit = false;
    for (size_t i = 0; i + 2 < m_Indices.size(); i += 3)
    {
        vector_t p0 = XMLoadFloat3(&m_Verticies[m_Indices[i]]);
        vector_t p1 = XMLoadFloat3(&m_Verticies[m_Indices[i + 1]]);
        vector_t p2 = XMLoadFloat3(&m_Verticies[m_Indices[i + 2]]);

        f32_t fDist = {};
        if (TriangleTests::Intersects(vLocalOrigin, vLocalDir, p0, p1, p2, fDist) && fDist < fMinDist)
        {
            fMinDist = fDist;
            bHit = true;
        }
    }
    if (bHit)
        fOutDist = fMinDist;
    return bHit;
}

shared_ptr<CMesh> CMesh::Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext, FILE* pFile, fmatrix_t PreTransformMatrix)
{
    auto pInstance = shared_ptr<CMesh>(new CMesh(pDevice, pContext));

    if (FAILED(pInstance->Initialize_Prototype_NonAnimMesh(pFile, PreTransformMatrix)))
    {
        MSG_BOX("Failed to Created : CMesh (Binary)");
        return nullptr;
    }
    return pInstance;
}

shared_ptr<CMesh> CMesh::Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext, FILE* pFile)
{
    auto pInstance = shared_ptr<CMesh>(new CMesh(pDevice, pContext));

    if (FAILED(pInstance->Initialize_Prototype_AnimMesh(pFile)))
    {
        MSG_BOX("Failed to Created : CMesh (Binary)");
        return nullptr;
    }
    return pInstance;
}
shared_ptr<CPrototype> CMesh::Clone(void* pArg)
{
	auto pInstance = shared_ptr<CMesh>(new CMesh(*this));

	if (FAILED(pInstance->Initialize(pArg)))
	{
		MSG_BOX("Failed to Clone : CMesh");
		return nullptr;
	}
	return pInstance;
}