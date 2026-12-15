#pragma once
#include "Client_Defines.h"
#include "Mouse.h"
NS_BEGIN(Engine)
class CTexture;
NS_END

NS_BEGIN(Client)

class CClient_Mouse : public CMouse
{
public:
	typedef struct tagMouseDesc : public CMouse::MOUSE_DESC
	{

	}CLIENT_MOUSE_DESC;
	enum class MOUSESTATE { CURSOR, DOT, BAR, ARROW, END };

private:
	CClient_Mouse(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
public:
	virtual ~CClient_Mouse() = default;

public:
	virtual		HRESULT		Initialize_Prototype() override;
	virtual		HRESULT		Initialize(void* pArg) override;
	virtual		void		Priority_Update(f32_t fDeltaTime)override;
	virtual		void		Update(f32_t fDeltaTime)override;
	virtual		void		Late_Update(f32_t fDeltaTime)override;
	virtual		HRESULT		Render() override;
	virtual		HRESULT		Render_Mesh(const XMMATRIX& matWorld, ID3D11RasterizerState* pRS) { return S_OK; }

	MOUSESTATE				GetMouseState() { return m_eMouseState; }
	void					SetMouseState(MOUSESTATE eMouseState) { m_eMouseState = eMouseState; }

	void					Add_AimSpreadRange(f32_t fRange) { m_fAimSpreadRange = min(m_fAimSpreadRange + fRange, 75.f); }
private:
	weak_ptr<class CPlayer>			m_pPlayer;
	weak_ptr<class CInven>			m_pInven;

	shared_ptr<CTexture>			m_pTextureCom = { nullptr };
	shared_ptr<CVertexShader>		m_pVS = { nullptr };
	shared_ptr<CPixelShader>		m_pPS = { nullptr };

	MOUSESTATE						m_eMouseState = {};
	float3_t						m_vPosVP = {0.f,0.f,2.f};

	ComPtr<ID3D11Buffer>			m_pVB = { nullptr };
	ComPtr<ID3D11Buffer>			m_pIB = { nullptr };
	uint32_t						m_iIndexCnt = {};
	ComPtr<ID3D11Buffer>			m_pInstanceVB = { nullptr };
	vector<float4x4_t>				m_WorldMats;
	
	f32_t							m_fAimSpreadRange = { 31.25f };
	f32_t							m_fTimer = { 0.f };

	float2_t						m_vRecoilRemain = {};

private:
	HRESULT					Ready_Components();
	HRESULT					Ready_InstanceBuffers();
	HRESULT					Render_Mesh(ID3D11Buffer* pInstanceVB, shared_ptr<CPixelShader> pPS, uint32_t iInstanceCnt);

public:
	static shared_ptr<CClient_Mouse> Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
	virtual shared_ptr<CPrototype> Clone(void* pArg) override;
};

NS_END