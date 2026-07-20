#pragma once

#include "CGameObject.h"

namespace Engine
{
	class CRcCol;
	class CTransform;
}

class CPlayer : public CGameObject
{
private:
	explicit CPlayer(LPDIRECT3DDEVICE9 pGraphicDev);
	virtual	 ~CPlayer();

public:
	virtual			HRESULT		Ready_GameObject();
	virtual			_int		Update_GameObject(const _float& fTimeDelta);
	virtual			void		LateUpdate_GameObject(const _float& fTimeDelta);
	virtual			void		Render_GameObject();

private:
	HRESULT			Add_Component();
	void			KeyInput(const _float& fTimeDelta);

private:
	Engine::CRcCol*		m_pBufferCom;
	Engine::CTransform* m_pTransformCom;

public:
	static CPlayer* Create(LPDIRECT3DDEVICE9 pGraphicDev);

private:
	virtual			void		Shoot();
	virtual			void		Free();
};

