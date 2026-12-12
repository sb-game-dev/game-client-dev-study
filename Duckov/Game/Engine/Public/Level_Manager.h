#pragma once
#include "Level.h"
NS_BEGIN(Engine)
class CLevel_Manager
{
private:
	CLevel_Manager();
public:
	~CLevel_Manager() = default;

public:
	HRESULT			Change_Level(int32_t iNewLevelIndex, shared_ptr<CLevel> pNewLevel);
	void			Update(f32_t fDeltaTime);
	HRESULT			Render();

	int32_t			Get_CurrentLevelIndex() { return m_iCurrentLevelIndex; }
	void			ReserveChangeLevel(int32_t iNextLevelIndex, shared_ptr<CLevel> pNextLevel);

private:
	int32_t						m_iCurrentLevelIndex = { -1 };
	
	int32_t						m_iNextLevelIndex = { -1 };
	bool_t						m_bReserveChangeLevel = { false };

	shared_ptr<CLevel>			m_pCurrentLevel = { nullptr };
	shared_ptr<CLevel>			m_pNextLevel = { nullptr };

public:
	static unique_ptr<CLevel_Manager>	Create();
};

NS_END