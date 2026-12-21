#pragma once


/* AABB, OBB, Sphere의 부모가 되는 클래스다.  */

#include "Engine_Defines.h"

NS_BEGIN(Engine)

class CBounding abstract 
{

public:
	typedef struct tagBoundingDesc
	{
		float3_t		vCenter = {};
	}BOUNDING_DESC;

protected:
	CBounding(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
public:	
	virtual ~CBounding() = default;

public:
	virtual HRESULT Initialize();
	virtual void Update(fmatrix_t WorldMatrix) = 0;
	virtual bool_t Intersect(COLLIDER eType, shared_ptr<CBounding> pTarget) = 0;
#ifdef _DEBUG
public:
	virtual HRESULT Render(shared_ptr<PrimitiveBatch<VertexPositionColor>> pBatch) = 0;
#endif
protected:
	ComPtr<ID3D11Device>				m_pDevice = { nullptr };
	ComPtr<ID3D11DeviceContext>			m_pContext = { nullptr };	
	bool_t								m_isCollision = { false };

};

NS_END