#pragma once
#include "Client_Defines.h"
#include "ContainerObject.h"

NS_BEGIN(Client)
class CDeadBox : public CContainerObject
{
public:
	enum class DEADBOX_TYPE { BBQ, BOX, END };

public:
	typedef struct tagDeadBoxDesc : public CContainerObject::CONTAINEROBJECT_DESC
	{
		DEADBOX_TYPE eDeadBox_Type = { DEADBOX_TYPE::BBQ };
		vector<shared_ptr<ITEM>> LootItmes;
		shared_ptr<class CInven> pInven = { nullptr };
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

public:
	void	Set_InteractiveUIActive(bool_t bFlag);
	void	Carried(f32_t fDeltaTime);
private:
	DEADBOX_TYPE m_eDeadBox_Type = { DEADBOX_TYPE::BBQ };

	shared_ptr<vector<shared_ptr<ITEM>>>		m_pLootItems;

private:
	shared_ptr<CVertexShader>				m_pVSCom = { nullptr };
	shared_ptr<CPixelShader>				m_pPSCom = { nullptr };
	shared_ptr<CModel>						m_pModelCom = { nullptr };

	weak_ptr<class CPlayer>					m_pPlayer;
	weak_ptr<class CSelectOption>			m_pSelecOption;
	weak_ptr<class CInven>					m_pInven;
	bool_t									m_bCarried = { false };

private:
	HRESULT			Ready_Components();
	HRESULT			Ready_PartObjects();
	HRESULT			Ready_ConstantBuffer();
	HRESULT			Update_ConstantBuffer();

	HRESULT			Bind_Shader();
	HRESULT			Bind_ShaderResources();

public:
	static shared_ptr<CDeadBox> Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
	virtual shared_ptr<CPrototype> Clone(void* pArg) override;
};

NS_END