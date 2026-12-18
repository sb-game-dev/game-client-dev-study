#pragma once
#include "Client_Defines.h"
#include "GameObject.h"
#include "ItemBox.h"

NS_BEGIN(Client)
class CItemBox_Manager : public CGameObject
{
public:
	typedef struct tagItemBox_Manager_Desc : public CGameObject::GAMEOBJECT_DESC
	{
		shared_ptr<class CTransform>	pPlayerTransform;
	}ITEMBOXMANAGER_DESC;
private:
	CItemBox_Manager(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
public:
	~CItemBox_Manager() = default;
public:
	virtual HRESULT Initialize_Prototype() override;
	virtual HRESULT Initialize(void* pArg) override;
	virtual	void	Priority_Update(f32_t fDeltaTime) override;
	virtual	void	Update(f32_t fDeltaTime) override;
	virtual	void	Late_Update(f32_t fDeltaTime) override;
	virtual HRESULT	Render() override;

public:
	void	Add_DeadBox(shared_ptr<class CItemBox> pItemBox) { m_ItemBoxes.push_back(pItemBox); }
	
private:
	vector<shared_ptr<class CItemBox>>	m_ItemBoxes;
	weak_ptr<CItemBox>					m_pFocusedItemBox;

	weak_ptr<class CTransform>			m_pPlayerTransform;

public:
	static shared_ptr<CItemBox_Manager> Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
	shared_ptr<CPrototype> Clone(void* pArg) override;

};

NS_END