#pragma once
#include "Client_Defines.h"
#include "Level.h"

NS_BEGIN(Client)
class CLevel_Base final : public CLevel
{
public:
	typedef struct tagLevelBase_Desc
	{
		float3_t vPlayerStartPos = {};
	}LEVELBASE_DESC;
private:
	CLevel_Base(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
public:
	~CLevel_Base() = default;

public:
	virtual		HRESULT		Initialize(void* pArg);
	virtual		void		Update(f32_t fDeltaTime) override;
	virtual		HRESULT		Render() override;
	virtual		bool_t		Spawn_Special(const MAPFILE_ENTRY& Entry, uint32_t iLevelIndex, const wstring_t& strLayerTag) override;

private:
	HRESULT Ready_Layer_BackGround(const tchar_t* pLayerTag);
	HRESULT Ready_Layer_GameObject(const tchar_t* pLayerTag);
	HRESULT Ready_Layer_Camera(const tchar_t* pLayerTag);
public:
	static shared_ptr<CLevel_Base> Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext, void* pArg = nullptr);
};

NS_END
