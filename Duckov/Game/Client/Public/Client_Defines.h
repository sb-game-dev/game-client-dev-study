#pragma once

// 클라이언트에서 제작하는 클래스들이 이용할 공통적인 것들
#include <Windows.h>
#include <memory>
#include <process.h> 
#include "Engine_Defines.h"
#include "GameInstance.h"
#include "Client_Tags.h"
#include "ItemIconTable.h"
#include "GameObject.h"
namespace Client
{
	static constexpr uint32_t g_iWinSizeX = 1600;
	static constexpr uint32_t g_iWinSizeY = 900;

	static constexpr f32_t g_fPlayerCloseUI = 1.5f;

	enum class LEVEL { STATIC, LOADING, MAIN_MENU, BASE, ZEROZONE, LAB_1, LAB_2, MAPTOOL, END };

	enum class PLAYER_ANIM {
		IDLE,
		WALK_FORWARD, WALK_BACKWARD, TPOS,
		IDLE_RH,
		WALK_FORWARD_RH, WALK_BACKWARD_RH,
		ROLL, ATTACK, ATTACK_L2R,
		WALK_LEFT, WALK_RIGHT, WALK_LEFT_RH_OUT, WALK_RIGHT_RH_OUT,
		RIDING, CARRY,
		END
	};

	enum class WOLF_ANIM {
		ATTACK, 
		BOUNCE, CLICKED, 
		DEATH, EAT, FEAR, FLY, 
		HIT, 
		IDLE_B, IDLE_C, 
		JUMP, ROLL, 
		RUN, SIT, SPIN, SWIM, 
		WALK, 
		IDLE_A, END
	};

	enum class DAMAGE_TYPE { BULLET, MELEE, END };


	inline const wchar_t* Get_MapFilePath(LEVEL eLevel)
	{
		switch (eLevel)
		{
		case LEVEL::BASE:		return L"../../../Resource/SceneData/Base.map";
		case LEVEL::ZEROZONE:	return L"../../../Resource/SceneData/ZeroZone.map";
		case LEVEL::LAB_1:		return L"../../../Resource/SceneData/Lab1.map";
		case LEVEL::LAB_2:		return L"../../../Resource/SceneData/Lab2.map";
		default:				return nullptr;
		}
	}

	inline bool_t Spawn_Monster(const MAPFILE_ENTRY& Entry, uint32_t iLevelIndex, const wstring_t& strLayerTag, const wstring_t& strModelTag, const wstring_t& PrototypeTag, void* pArg = nullptr)
	{
		uint32_t iNumObject = {};

		while (CGameInstance::Get().Find_GameObject(iLevelIndex, strLayerTag, PrototypeTag + to_wstring(iNumObject)))
			++iNumObject;

		auto pCloneObject = dynamic_pointer_cast<CGameObject>(CGameInstance::Get().Clone_Prototype(iLevelIndex, PrototypeTag, pArg));
		pCloneObject->Get_Transform()->Set_WorldMatrix(CMapFile::Compute_WorldMatrix(Entry));

		shared_ptr<CNavigation> pNavivation;
		pCloneObject->Get_Component(pNavivation);
		if (nullptr != pNavivation)
			pNavivation->Reset_CurrentCell(pCloneObject->Get_Transform()->Get_State(STATE::POSITION));

		if (FAILED(CGameInstance::Get().Add_GameObject(iLevelIndex, strLayerTag, PrototypeTag + to_wstring(iNumObject), pCloneObject)))
			return false;
		else
			return true;
	}

	inline shared_ptr<CPrototype> Spawn_LootBox(const MAPFILE_ENTRY& Entry, uint32_t iLevelIndex, const wstring_t& strLayerTag, void* pArg = nullptr)
	{
		uint32_t iNumObject = {};

		while (CGameInstance::Get().Find_GameObject(iLevelIndex, strLayerTag, Proto::Obj_LootBox + to_wstring(iNumObject)))
			++iNumObject;
		auto pCloneItemBox = CGameInstance::Get().Clone_Prototype(iLevelIndex, Proto::Obj_LootBox, pArg);
		CGameInstance::Get().Add_GameObject(iLevelIndex, strLayerTag, Proto::Obj_LootBox + to_wstring(iNumObject), dynamic_pointer_cast<CGameObject>(pCloneItemBox));
		
		return pCloneItemBox;
	}
};

using namespace std;
using namespace Client;
using namespace Engine;

extern HWND	g_hWnd; 
extern HINSTANCE hInst;

#include "Item_Defines.h"

enum class EQUIP_SLOT
{
	GUN_1, GUN_2,       // 총기 ×2
	MELEE,              // 근접 무기
	HEAD, BODY,         // 머리, 신체
	FACE, HEADSET,      // 얼굴, 헤드폰
	BACKPACK,           // 가방
	TOTEM_1, TOTEM_2,   // 토템 ×2
	END
};


enum class QUICK_SLOT
{
	QUICK_3, QUICK_4, QUICK_5,    // 단축키 3~5
	QUICK_6, QUICK_7, QUICK_8,    // 단축키 6~8
	END
};


