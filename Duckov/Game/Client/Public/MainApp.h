#pragma once

#include "Client_Defines.h"

NS_BEGIN(Client)

class CMainApp final// 자식 클래스
{
private:
	CMainApp();
public:
	~CMainApp();// 스마트 포인터를 사용하기 때문에 default로 설정. = default -> {}한 것과 같음. 가독성이 높음 
				// 이었으나 GameInstance의 멤버를 지워야 하기 때문에 소멸자 몸체 완성해줌

public:
	HRESULT		Initialize();
	void		Update(f32_t fDeltaTime);
	HRESULT		Render();

private:
	ComPtr<ID3D11Device>				m_pDevice = { nullptr };
	ComPtr<ID3D11DeviceContext>			m_pContext = { nullptr };

private:
	shared_ptr<CConstantBuffer>		m_pCB_RoofCutHeight = { nullptr };
	float4_t						m_vRoofCutHeight = { 1e6f ,1e6f,1e6f,1e6f };

#ifdef _DEBUG
private:
	ULONGLONG		m_dwTime = {};
	int				m_iFPS = {};
	TCHAR			m_szFPS[32] = {};
#endif // _DEBUG

private:
	HRESULT		Ready_DefaultSetting();
	HRESULT		Start_Level(LEVEL eStartLevelID);
	HRESULT		Ready_Prototype_For_StaticLV();
	HRESULT		Ready_Static_Layer();

	void		Test_Write();
	void		Test_Read();
public:
	static		unique_ptr<CMainApp>		Create();
};

NS_END
