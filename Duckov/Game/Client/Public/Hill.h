#pragma once
#include "Client_Defines.h"
#include "MapObject.h"

NS_BEGIN(Client)
class CHill : public CMapObject
{
public:
	typedef struct tagHillDesc : public MAPOBJECT_DESC
	{
		wstring_t strLayerPath = L"Duckov_Extract/Terrain/Terrain_GroundZero_Crop/Layer%d.png";
	}HILL_DESC;
private:
	CHill(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
public:
	~CHill() = default;

public:
	virtual HRESULT		Initialize_Prototype() override;
	virtual HRESULT		Initialize(void* pArg) override;
	virtual	void		Priority_Update(f32_t fDeltaTime) override;
	virtual	void		Update(f32_t fDeltaTime) override;
	virtual	void		Late_Update(f32_t fDeltaTime) override;
	virtual HRESULT		Render() override;

	virtual f32_t		GetHeight(f32_t x, f32_t z);
	virtual float4_t	GetPlane(f32_t x, f32_t z);

	virtual bool_t		Raycast(fvector_t vRayOrigin, fvector_t vRayDir, float3_t& vOutHitPos, f32_t& fOutDist) override;

#ifdef _DEBUG
	void				Add_Cell(float3_t* vPoints) { m_pNavigationCom->Add_Cell(vPoints); }
#endif

public:
	const wstring_t& Get_LayerPath() const { return m_strLayerPath; }

private:
	wstring_t m_strLayerPath;

private:
	shared_ptr<CTexture>			m_pBlendCom = { nullptr };
	shared_ptr<CTexture>			m_pLayerCom = { nullptr };
	shared_ptr<CVIBuffer_Terrain>	m_pBufferCom = { nullptr };
	shared_ptr<CVertexShader>		m_pVS = { nullptr };
	shared_ptr<CPixelShader>		m_pPS = { nullptr };
	shared_ptr<CNavigation>			m_pNavigationCom = { nullptr };


	
private:
	HRESULT			Ready_Components();
	HRESULT			Ready_ConstantBuffer();
	HRESULT			Update_ConstantBuffer(const matrix_t& matWorld);

	virtual			HRESULT Bind_Shader(shared_ptr<CVertexShader> pVS = nullptr, shared_ptr<CPixelShader> pPS = nullptr);
	virtual			HRESULT Bind_ShaderResources(const matrix_t& matWorld = XMMatrixIdentity());

public:
	static shared_ptr<CHill> Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
	virtual shared_ptr<CPrototype> Clone(void* pArg) override;
};

NS_END