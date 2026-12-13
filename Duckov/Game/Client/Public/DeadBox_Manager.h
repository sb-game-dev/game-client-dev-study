#pragma once
#include "Client_Defines.h"
#include "GameObject.h"
#include "DeadBox.h"

NS_BEGIN(Client)
class CDeadBox_Manager : public CGameObject
{
public:
	typedef struct tagDeadBox_Manager_Desc : public CGameObject::GAMEOBJECT_DESC
	{
		shared_ptr<class CTransform>	pPlayerTransform;
	}DEADBOXMANAGER_DESC;
private:
	CDeadBox_Manager(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
public:
	~CDeadBox_Manager() = default;
public:
	virtual HRESULT Initialize_Prototype() override;
	virtual HRESULT Initialize(void* pArg) override;
	virtual	void	Priority_Update(f32_t fDeltaTime) override;
	virtual	void	Update(f32_t fDeltaTime) override;
	virtual	void	Late_Update(f32_t fDeltaTime) override;
	virtual HRESULT	Render() override;

public:
	void	Add_DeadBox(shared_ptr<class CDeadBox> pDeadBox) { m_DeadBoxes.push_back(pDeadBox); }
	
private:
	vector<shared_ptr<class CDeadBox>>	m_DeadBoxes;
	weak_ptr<CDeadBox>					m_pFocusedDeadBox;

	weak_ptr<class CTransform>			m_pPlayerTransform;

public:
	static shared_ptr<CDeadBox_Manager> Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
	shared_ptr<CPrototype> Clone(void* pArg) override;

};

NS_END