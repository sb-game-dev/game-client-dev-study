#pragma once

#include "Engine_Defines.h"
#include "MapFile.h"
NS_BEGIN(Engine)
class ENGINE_DLL CLevel abstract //객체화 되지 않는다(x) 자식객체를 생성해야만 객체화 된다.(O)
{
protected:
	CLevel(ComPtr<ID3D11Device>pDevice, ComPtr<ID3D11DeviceContext> pContext);

public:
	virtual ~CLevel() = default;
public:
	virtual HRESULT Initialize();
	virtual void	Update(f32_t fDeltaTime);
	virtual HRESULT	Render();
	virtual HRESULT	Load_Scene(const wstring& strPath, uint32_t iLevelIndex, wstring_t strLayerTag);
	virtual HRESULT	Load_Scene_Instanced(const wstring& strPath, uint32_t iLevelIndex, wstring_t strLayerTag, uint32_t iMinInstances = 2);

	virtual void	Process_Collision(const vector<shared_ptr<class CGameObject>>& vecObjects);
	virtual void	Process_Collision(const map<const wstring_t ,shared_ptr<class CGameObject>>& vecDstObjects, const map<const wstring_t, shared_ptr<class CGameObject>>& vecSrcObjects);
protected:
	virtual HRESULT	Spawn_StaticProp(const MAPFILE_ENTRY& Entry, uint32_t iLevelIndex, const wstring_t& strLayerTag, const wstring_t& strObjTag);
	virtual bool_t	Spawn_Special(const MAPFILE_ENTRY& Entry, uint32_t iLevelIndex, const wstring_t& strLayerTag) { return false; }

protected:
	uint32_t m_iPropIndex = {};
	uint32_t m_iGroupIndex = {};

protected:
	ComPtr<ID3D11Device>		m_pDevice = { nullptr };
	ComPtr<ID3D11DeviceContext> m_pContext = { nullptr };
};
NS_END
