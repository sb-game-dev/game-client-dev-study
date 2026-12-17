#pragma once
#include "Client_Defines.h"
#include "ContainerObject.h"

NS_BEGIN(Client)
class CDoor_Swing : public CContainerObject
{
public:
	typedef struct tagDoor_SwingDesc : public CContainerObject::CONTAINEROBJECT_DESC
	{
		wstring_t strOptionTag;
		shared_ptr<class CInven> pInven = { nullptr }; 
		f32_t fSwingSign = { 1.f };
	}DOOR_SWING_DESC;
private:
	CDoor_Swing(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
public:
	~CDoor_Swing() = default;

public:
	virtual HRESULT Initialize_Prototype() override;
	virtual HRESULT Initialize(void* pArg) override;
	virtual	void	Priority_Update(f32_t fDeltaTime) override;
	virtual	void	Update(f32_t fDeltaTime) override;
	virtual	void	Late_Update(f32_t fDeltaTime) override;
	virtual HRESULT	Render() override;

private:
	bool_t							m_bSwingState = { false };
	bool_t							m_bOpen = { false };

	f32_t							m_fStartYaw = {};
	f32_t							m_fCurrnetYaw = {};
	f32_t							m_fDeltaAngle = { 0.6f }; 
	f32_t							m_fSwingSign = { 1.f };

private:
	bool_t							m_bCheckActiveNavCell = { false };
	vector<int32_t>					m_DeactiveCellIndices;

private:
	weak_ptr<class CSelectOption>	m_pSelecOption;
	weak_ptr<class CInven>			m_pInven;

	wstring_t						m_strOptionTag;

private:
	shared_ptr<CCube_Collider>		m_pCube_Collider = { nullptr };
	shared_ptr<CVertexShader>		m_pVSCom = { nullptr };
	shared_ptr<CPixelShader>		m_pPSCom = { nullptr };
	shared_ptr<CModel>				m_pModelCom = { nullptr };

	shared_ptr<CNavigation>			m_pNavigationCom = { nullptr };

private:
	HRESULT			Ready_Components();
	HRESULT			Ready_PartObjects();
	HRESULT			Ready_ConstantBuffer();
	HRESULT			Update_ConstantBuffer();

	HRESULT			Bind_Shader();
	HRESULT			Bind_ShaderResources();

private:
	void			Swing(f32_t fDeltaTime);
	void			OpenDoor(f32_t fDeltaTime);
	void			CloseDoor(f32_t fDeltaTime);
public:
	static shared_ptr<CDoor_Swing> Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
	virtual shared_ptr<CPrototype> Clone(void* pArg) override;
};

NS_END