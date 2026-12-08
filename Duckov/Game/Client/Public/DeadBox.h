#pragma once
#include "Client_Defines.h"
#include "GameObject.h"

NS_BEGIN(Client)
class CDeadBox : public CGameObject
{
public:
	enum class DEADBOX_TYPE { BBQ, BOX, END };
public:
	typedef struct tagDeadBoxDesc : public CGameObject::GAMEOBJECT_DESC
	{
		DEADBOX_TYPE eDeadBox_Type = { DEADBOX_TYPE::BBQ };
	}DEADBOX_DESC;
private:
	CDeadBox(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
public:
	~CDeadBox() = default;

public:
	virtual HRESULT Initialize_Prototype() override;
	virtual HRESULT Initialize(void* pArg) override;
	virtual	void	Priority_Update(f32_t fDeltaTime) override;
	virtual	void	Update(f32_t fDeltaTime) override;
	virtual	void	Late_Update(f32_t fDeltaTime) override;
	virtual HRESULT	Render() override;


private:
	DEADBOX_TYPE m_eDeadBox_Type = { DEADBOX_TYPE::BBQ };

private:
	shared_ptr<CVertexShader>				m_pVSCom = { nullptr };
	shared_ptr<CPixelShader>				m_pPSCom = { nullptr };
	shared_ptr<CModel>						m_pModelCom = { nullptr };

private:
	HRESULT			Ready_Components();
	HRESULT			Ready_ConstantBuffer();
	HRESULT			Update_ConstantBuffer();

	HRESULT			Bind_Shader();
	HRESULT			Bind_ShaderResources();

public:
	static shared_ptr<CDeadBox> Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
	virtual shared_ptr<CPrototype> Clone(void* pArg) override;
};

NS_END