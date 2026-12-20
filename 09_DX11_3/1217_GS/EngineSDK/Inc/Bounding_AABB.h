#pragma once

#include "Bounding.h"

NS_BEGIN(Engine)

class CBounding_AABB final : public CBounding
{
public:
	typedef struct tagBoundingAABBDesc final : public CBounding::BOUNDING_DESC
	{
		float3_t		vSize = {};
	}AABB_DESC;

private:
	CBounding_AABB(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
public:
	virtual ~CBounding_AABB() = default;

public:
	const shared_ptr<BoundingBox> Get_Desc() const {
		return m_pDesc;
	}

public:
	virtual HRESULT Initialize(CBounding::BOUNDING_DESC* pArg);
	virtual void Update(fmatrix_t WorldMatrix) override;
	virtual bool_t Intersect(COLLIDER eType, shared_ptr<CBounding> pTarget) override;
#ifdef _DEBUG
public:
	virtual HRESULT Render(shared_ptr<PrimitiveBatch<VertexPositionColor>> pBatch) override;
#endif
private:
	shared_ptr<BoundingBox>				m_pOriginalDesc = { nullptr };
	shared_ptr<BoundingBox>				m_pDesc = { nullptr };

private:
	bool_t Intersect_AABB(shared_ptr<CBounding_AABB> pTarget);
	float3_t Compute_Min();
	float3_t Compute_Max();

public:
	static  shared_ptr<CBounding_AABB> Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext, CBounding::BOUNDING_DESC* pArg);

};

NS_END