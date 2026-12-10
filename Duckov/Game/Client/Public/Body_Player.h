#pragma once
#include"Client_Defines.h"
#include "PartObject.h"
NS_BEGIN(Client)
class CBody_Player:public CPartObject
{
public:
	typedef struct tagBodyDesc : public CPartObject::PARTOBJECT_DESC
	{
		float4_t*	pGroundPlane = { nullptr };
		const wchar_t* pModelTag = { nullptr };
		LEVEL		eBodyLevel = {};
	}BODY_DESC;
private:
	CBody_Player(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
public:
	virtual ~CBody_Player() = default;

public:
	const float4x4_t* Get_SocketMatrix(const char_t* pBoneName);

public:
	virtual HRESULT Initialize_Prototype() override;
	virtual HRESULT Initialize(void* pArg) override;
	
	virtual void Priority_Update(f32_t fDeltaTime) override;
	virtual void Update(f32_t fDeltaTime) override;
	virtual void Late_Update(f32_t fDeltaTime) override;
	
	virtual HRESULT Render() override;
	virtual HRESULT	Render_Reflection(const matrix_t& matReflect) override;
	virtual HRESULT	Render_Shadow() override;
	virtual HRESULT	Render_Occluded() override;

public:
	bool_t	Is_Animation_Finished(bool_t IsUpper = false);
	void	Set_UpperAnimationInActive(f32_t fBlendDuration = 0.2f);
	void	Change_Animation(PLAYER_ANIM eMoveState, bool_t bUpper, f32_t fAnimPlaySpeed, f32_t fBlendDuration);

	f32_t			Get_CurrentTrackPosition(bool_t Is_Upper);
	f32_t			Get_Duration(bool_t Is_Upper);

	PLAYER_ANIM		Get_UpperAnimState() { return m_eUpperAnimState; }
	PLAYER_ANIM		Get_LowerAnimState() { return m_eLowerAnimState; }

	BoundingBox		Get_AABB() { return m_pModelCom->GetBoundingBox(); }

	HRESULT			Change_Model(const wstring_t& strModelPath);

private:
	float4_t*						m_pGroundPlane = { nullptr };

	shared_ptr<CModel>				m_pModelCom = { nullptr };
	shared_ptr<CVertexShader>		m_pVSCom = { nullptr };
	shared_ptr<CPixelShader>		m_pPSCom = { nullptr };
	shared_ptr<CPixelShader>		m_pPS_Shadow = { nullptr };
	shared_ptr<CPixelShader>		m_pPS_Occluded = { nullptr };

	const wchar_t*	m_pModelTag = { nullptr };
	LEVEL			m_eBodyLevel = {};

private:
	PLAYER_ANIM						m_eLowerAnimState = { PLAYER_ANIM::END };
	PLAYER_ANIM						m_eUpperAnimState = { PLAYER_ANIM::END };

private:
	HRESULT Ready_Components();

	HRESULT Bind_Shader(shared_ptr<CVertexShader> pVS = nullptr, shared_ptr<CPixelShader> pPS = nullptr);
	HRESULT Bind_ShaderResources(const matrix_t& matWorld);
	
	HRESULT	Render_Mesh(const matrix_t& matWorld, shared_ptr<CPixelShader> pPS);

public:
	static shared_ptr<CBody_Player> Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
	virtual shared_ptr<CPrototype> Clone(void* pArg) override;
};

NS_END