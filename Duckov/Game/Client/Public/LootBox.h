#pragma once
#include "Client_Defines.h"
#include "ContainerObject.h"

NS_BEGIN(Client)
class CLootBox : public CContainerObject
{
public:
	typedef struct tagLootBoxDesc : public CContainerObject::CONTAINEROBJECT_DESC
	{
		wstring_t strOptionTag;
		vector<shared_ptr<ITEM>> LootItems;
		shared_ptr<class CInven> pInven = { nullptr };
	}LOOTBOX_DESC;
private:
	CLootBox(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
public:
	~CLootBox() = default;

public:
	virtual HRESULT Initialize_Prototype() override;
	virtual HRESULT Initialize(void* pArg) override;
	virtual	void	Priority_Update(f32_t fDeltaTime) override;
	virtual	void	Update(f32_t fDeltaTime) override;
	virtual	void	Late_Update(f32_t fDeltaTime) override;
	virtual HRESULT	Render() override;

public:
	void	Set_InteractiveUIActive(bool_t bFlag);

private:
	shared_ptr<vector<shared_ptr<ITEM>>>		m_pLootItems;

private:
	weak_ptr<class CSelectOption>	m_pSelecOption;
	weak_ptr<class CInven>			m_pInven;

	wstring_t						m_strOptionTag;

private:
	HRESULT			Ready_PartObjects();

public:
	static shared_ptr<CLootBox> Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
	virtual shared_ptr<CPrototype> Clone(void* pArg) override;
};

NS_END