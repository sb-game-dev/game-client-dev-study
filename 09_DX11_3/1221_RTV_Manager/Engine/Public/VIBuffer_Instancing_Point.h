#pragma once

#include "VIBuffer_Instancing.h"

NS_BEGIN(Engine)

class ENGINE_DLL CVIBuffer_Instancing_Point final : public CVIBuffer_Instancing
{
public:
	typedef struct tagInstancingParticleDesc : public CVIBuffer_Instancing::INSTANCING_DESC
	{
		bool_t				isLoop;
		float2_t			vSpeed;
		float2_t			vLifeTime;
		float3_t			vPivot;
	}INSTANCING_PARTICLE_DESC;
private:
	CVIBuffer_Instancing_Point(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
public:
	virtual ~CVIBuffer_Instancing_Point() = default;

public:
	virtual HRESULT Initialize_Prototype(const INSTANCING_DESC* pArg);
	virtual HRESULT Initialize(void* pArg) override; 
	virtual HRESULT Bind_Resources() override;
	virtual HRESULT Render() override;
public:
	void Drop(f32_t fTimeDelta);
	void Explosion(f32_t fTimeDelta);


private:
	shared_ptr<VTXINSTANCE_PARTICLE[]>			m_pInstanceVertices = { nullptr };
	shared_ptr<f32_t[]>							m_pSpeeds = { nullptr };
	bool_t										m_isLoop = { false };
	float3_t									m_vPivot = {};

public:
	static shared_ptr<CVIBuffer_Instancing_Point> Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext, const INSTANCING_DESC* pArg);
	virtual shared_ptr<CPrototype> Clone(void* pArg);
};

NS_END