#pragma once
#include "VIBuffer.h"
NS_BEGIN(Engine)
class ENGINE_DLL CVIBuffer_Cell : public CVIBuffer
{
private:
	CVIBuffer_Cell(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);

public:
	~CVIBuffer_Cell() = default;
public:
	virtual HRESULT Initialize_Prototype(float3_t* pPoints, float4_t vColor);
	virtual HRESULT Initialize(void* pArg) override;

public:
	static shared_ptr<CVIBuffer_Cell> Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext, float3_t* pPoints, float4_t vColor);
	virtual shared_ptr<CPrototype> Clone(void* pArg) override;

};

NS_END