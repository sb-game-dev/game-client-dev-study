#pragma once

#include "Bounding.h"

NS_BEGIN(Engine)

class CBounding_Sphere final : public CBounding
{
public:
	typedef struct tagBoundingSphereDesc final : public CBounding::BOUNDING_DESC
	{
		f32_t		fRadius = {};
	}SPHERE_DESC;

private:
	CBounding_Sphere(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
public:
	virtual ~CBounding_Sphere() = default;

public:
	virtual HRESULT Initialize(CBounding::BOUNDING_DESC* pArg);
	virtual void Update(fmatrix_t WorldMatrix) override;
#ifdef _DEBUG
public:
	virtual HRESULT Render(shared_ptr<PrimitiveBatch<VertexPositionColor>> pBatch) override;
#endif
private:
	shared_ptr<BoundingSphere>				m_pOriginalDesc = { nullptr };
	shared_ptr<BoundingSphere>				m_pDesc = { nullptr };

public:
	static  shared_ptr<CBounding_Sphere> Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext, CBounding::BOUNDING_DESC* pArg);

};

NS_END