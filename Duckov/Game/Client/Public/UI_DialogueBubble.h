#pragma once

#include "Client_Defines.h"
#include "PartObject.h"
NS_BEGIN(UI_DialogueBubble)
constexpr f32_t WIDTH = 88.f, HEIGHT = 70.f;
NS_END

NS_BEGIN(Client)

class CUI_DialogueBubble : public CPartObject
{
public:
	typedef struct tagUI_DialogueBubbleDesc : public CPartObject::PARTOBJECT_DESC
	{
		
	}UIDIALOGUEBUBBLE_DESC;

	enum class BUBBLE_TYPE { QUESTION, EXCLAMATION, RELOADING, END };

private:
	CUI_DialogueBubble(ComPtr<ID3D11Device>pDevice, ComPtr<ID3D11DeviceContext>pContext);
public:
	~CUI_DialogueBubble() = default;

public:
	virtual		HRESULT		Initialize_Prototype() override;
	virtual		HRESULT		Initialize(void* pArg) override;
	virtual		void		Priority_Update(f32_t fDeltaTime)override;
	virtual		void		Update(f32_t fDeltaTime)override;
	virtual		void		Late_Update(f32_t fDeltaTime)override;
	virtual		HRESULT		Render() override;


public:
	void	Initialize_HitAnimation();
	void	Set_DialogeBubbleType(BUBBLE_TYPE eType);

private:
	shared_ptr<CTexture>			m_pTextureCom;
	shared_ptr<CVertexShader>		m_pVSCom;
	shared_ptr<CPixelShader>		m_pPSCom;
	ComPtr<ID3D11Buffer>			m_pVB = { nullptr };
	ComPtr<ID3D11Buffer>			m_pIB = { nullptr };
	uint32_t						m_iIndexCnt = {};
	ComPtr<ID3D11Buffer>			m_pInstanceVB;
	static constexpr uint32_t		m_iMaxInstance = 1024;
	vector<VTXUI_INSTANCE>			m_Instances;

	weak_ptr<class CInven>			m_pInven;

private:
	BUBBLE_TYPE						m_eDialogueState = { BUBBLE_TYPE::QUESTION };
	f32_t							m_fDialogeMaxTimer = { 2.f };
	f32_t							m_fDialogeTimer = { m_fDialogeMaxTimer };


private:
	HRESULT					Ready_Components();
	HRESULT					Ready_InstanceBuffer();
	void					Build_Instances();


	void					Push_Icon(f32_t fLeft, f32_t fTop, f32_t fWidth, f32_t fHeight, int32_t iIcon, float4_t vColor);

public:
	static shared_ptr<CUI_DialogueBubble>	Create(ComPtr<ID3D11Device>pDevice, ComPtr<ID3D11DeviceContext>pContext);
	shared_ptr<CPrototype>	Clone(void* pArg) override;
};

NS_END