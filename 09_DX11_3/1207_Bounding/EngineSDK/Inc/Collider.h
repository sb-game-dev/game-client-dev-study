#pragma once

#include "Component.h"
#include "Bounding_AABB.h"

NS_BEGIN(Engine)

class ENGINE_DLL CCollider final : public CComponent
{
protected:
	CCollider(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
public:
	virtual ~CCollider() = default;

public:
	virtual HRESULT Initialize_Prototype(COLLIDER eType);
	virtual HRESULT Initialize(void* pArg) override;
public:
	void Update(fmatrix_t WorldMatrix);
private:
	COLLIDER							m_eType = { COLLIDER::END };
	shared_ptr<class CBounding>			m_pBounding = { nullptr };

public:
	static shared_ptr<CCollider> Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext, COLLIDER eType);
	virtual shared_ptr<CPrototype> Clone(void* pArg) override;

};

NS_END 