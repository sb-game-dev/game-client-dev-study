#pragma once

#include "VIBuffer.h"

NS_BEGIN(Engine)

class ENGINE_DLL CVIBuffer_Instancing abstract : public CVIBuffer
{
public:
	typedef struct tagInstancingDesc
	{
		uint32_t			iNumInstances;
		float3_t			vRange;
		float3_t			vCenter;
		float2_t			vSize;
	}INSTANCING_DESC;
protected:
	CVIBuffer_Instancing(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);

public:
	virtual ~CVIBuffer_Instancing() = default;

public:
	virtual HRESULT Initialize_Prototype() override;
	virtual HRESULT Initialize(void* pArg) override;
public:
	virtual HRESULT Bind_Resources() override;
	virtual HRESULT Render() override;

protected:
	ComPtr<ID3D11Buffer>				m_pVBInstance = { nullptr };
	uint32_t							m_iInstanceStride = { };
	uint32_t							m_iNumInstances = {};
	D3D11_BUFFER_DESC					m_InstanceBufferDesc{};


public:
	virtual shared_ptr<CPrototype> Clone(void* pArg) = 0;
};

NS_END