#pragma once
#include "Client_Defines.h"
#include "ContainerObject.h"

NS_BEGIN(Client)
class CItemBox : public CContainerObject
{
public:
	typedef struct tagItemBoxDesc : public CContainerObject::CONTAINEROBJECT_DESC
	{
		wstring_t strOptionTag;
		vector<shared_ptr<ITEM>> LootItems;
		shared_ptr<class CInven> pInven = { nullptr };
	}ITEMBOX_DESC;
protected:
	CItemBox(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
public:
	~CItemBox() = default;

public:
	virtual HRESULT Initialize_Prototype() override;
	virtual HRESULT Initialize(void* pArg) override;
	virtual	void	Priority_Update(f32_t fDeltaTime) override;
	virtual	void	Update(f32_t fDeltaTime) override;
	virtual	void	Late_Update(f32_t fDeltaTime) override;
	virtual HRESULT	Render() override;

public:
	void	Set_InteractiveUIActive(bool_t bFlag);

protected:
	shared_ptr<vector<shared_ptr<ITEM>>>		m_pLootItems;

protected:
	weak_ptr<class CSelectOption>	m_pSelecOption;
	weak_ptr<class CInven>			m_pInven;

	wstring_t						m_strOptionTag;


public:
	static shared_ptr<CItemBox> Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
	virtual shared_ptr<CPrototype> Clone(void* pArg) override;
};

NS_END