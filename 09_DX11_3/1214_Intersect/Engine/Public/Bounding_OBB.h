#pragma once

#include "Bounding.h"

NS_BEGIN(Engine)

class CBounding_OBB final : public CBounding
{
public:
	typedef struct tagBoundingOBBDesc final : public CBounding::BOUNDING_DESC
	{
		float3_t		vSize = {};
		float3_t		vRotation = {};
	}OBB_DESC;

	struct tagOBBDesc
	{
		float3_t		vCenter = {};
		float3_t		vCenterDir[3] = {};
		float3_t		vAlignDir[3] = {};
	};

private:
	CBounding_OBB(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
public:
	virtual ~CBounding_OBB() = default;
public:
	const shared_ptr<BoundingOrientedBox> Get_Desc() const {
		return m_pDesc;
	}
public:
	virtual HRESULT Initialize(CBounding::BOUNDING_DESC* pArg);
	virtual void Update(fmatrix_t WorldMatrix) override;
	bool_t Intersect(COLLIDER eType, shared_ptr<CBounding> pTarget);
#ifdef _DEBUG
public:
	virtual HRESULT Render(shared_ptr<PrimitiveBatch<VertexPositionColor>> pBatch) override;
#endif
private:
	shared_ptr<BoundingOrientedBox>				m_pOriginalDesc = { nullptr };
	shared_ptr<BoundingOrientedBox>				m_pDesc = { nullptr };

private:
	bool_t Intersect_OBB(shared_ptr<CBounding_OBB> pTarget);
	tagOBBDesc Compute_OBBDesc();

public:
	static  shared_ptr<CBounding_OBB> Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext, CBounding::BOUNDING_DESC* pArg);

};

NS_END