#pragma once
#include "Client_Defines.h"
#include "Level.h"

NS_BEGIN(Client)
class CLevel_Lab1 final : public CLevel
{
public:
	typedef struct tagLevelLab1_Desc
	{
		float3_t vPlayerStartPos = {};
	}LEVELLAB1_DESC;

private:
	CLevel_Lab1(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
public:
	~CLevel_Lab1() = default;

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
	static shared_ptr<CLevel_Lab1> Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext, void* pArg = nullptr);
};

NS_END
