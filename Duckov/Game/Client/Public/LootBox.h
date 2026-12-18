#pragma once
#include "ItemBox.h"

NS_BEGIN(Client)
class CLootBox : public CItemBox
{
public:
	typedef struct tagLootBoxDesc : public CItemBox::ITEMBOX_DESC
	{
		wstring_t strOptionTag;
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

private:
	wstring_t						m_strOptionTag;

private:
	HRESULT			Ready_PartObjects();

public:
	static shared_ptr<CLootBox> Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
	virtual shared_ptr<CPrototype> Clone(void* pArg) override;
};

NS_END