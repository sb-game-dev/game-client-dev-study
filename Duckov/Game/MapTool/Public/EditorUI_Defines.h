#pragma once
#include "MapTool_Defines.h"
#include "MapObject.h"

NS_BEGIN(MapTool)

inline constexpr ImGuiWindowFlags g_FixedPanelFlags =
ImGuiWindowFlags_NoMove                 // 제목 표시줄을 드래그해도 안 움직임
| ImGuiWindowFlags_NoResize             // 모서리를 끌어도 크기 안 바뀜
| ImGuiWindowFlags_NoCollapse           // 제목 표시줄의 접기 버튼 제거
| ImGuiWindowFlags_NoSavedSettings;     // 창 정보를 저장하지 않음

// 창 하나의 위치와 크기 (CEditorUI::Calc_Layout에서 계산)
struct PANEL_RECT
{
	f32_t fX, fY, fW, fH;
};

// 패널끼리 같이 쓰는 상태
// CEditorUI가 소유하고, 각 패널은 참조로 받는다.
struct EDITOR_CONTEXT
{
	// Scene 창
	float2_t	vImageMin = {};					// 화면 기준 씬 이미지 좌상단 (피킹용)
	float2_t	vImageSize = {};				// 씬 이미지 크기 (피킹에서 NDC로 바꿀 때 나누는 값)
	bool_t		bSceneHovered = {};				// 씬 이미지 위에 마우스가 있는지
	bool_t		bSceneFocused = {};				// Scene 창이 포커스인지 -> 카메라 조작 허용
	
	// 오브젝트 선택
	// Hierarchy가 바꾸고 Inspector가 읽는다. (나중에 Scene 피킹도 여기에 쓴다)
	weak_ptr<CMapObject>	pSelected;			// weak_ptr: 지워지면 자동으로 만료
	weak_ptr<CMapObject>	pCopyObject;			// weak_ptr: 지워지면 자동으로 만료
	wstring_t				strSelectedTag;		// 선택된 객체의 이름 ("Prop_01")
	uint32_t				iNumObject = {};		// "Prop_N"의 N
	wstring_t				strBrushModelTag = {};	// 브러쉬에 사용할 현재 모델의 태그

	void Select(const wstring_t& strTag, shared_ptr<CGameObject> pObject)
	{
		strSelectedTag = strTag;
		pSelected = dynamic_pointer_cast<CMapObject>(pObject);
	}
	void Clear_Selection()
	{
		pSelected.reset();
		strSelectedTag.clear();
	}
	
	// 선택한 객체가 지워졌으면 선택 해제
	void Validate_Selection()
	{
		auto pObject = pSelected.lock();
		if (nullptr == pObject || pObject->Is_Dead())
			Clear_Selection();
	}
	void SetBrushModelTag(const wstring_t& strModelTag)
	{
		strBrushModelTag = strModelTag;
	}

	vector<float3_t> m_Points;
	vector<shared_ptr<class CCell>> m_Cells;
	weak_ptr<class CNavigation> m_pNavigation;
	void Add_Cell(shared_ptr<class CCell> pCell)
	{
		m_Cells.push_back(pCell);
	}
};

// 빈 곳 우클릭 메뉴에 보일 배치 가능한 목록
struct PLACEABLE
{
	const char* pName;				// 메뉴에 보일 이름
	const wchar_t* pPrototypeTag;		// Add_GameObject에 넘길 프로토타입 태그
};

static constexpr PLACEABLE s_Placeables[] = {
	{ "Add Static_Prop", Proto::Obj_StaticProp },
	{ "Add Base_Terrain",  Proto::Obj_BaseTerrain1 },
	{ "Add ZeroZone_Terrain", Proto::Obj_Hill },
	{ "Add Lab_Terrain1", Proto::Obj_LabTerrain1 },
};

// { 표시 이름, 경로 } 목록 (Inspector 콤보, Hierarchy 생성 기본값)
struct MODEL_COMBO
{
	string    strDisplayName;  // 콤보에 보일 이름 (ImGui용 UTF-8)
	wstring_t strPrototypeTag;         // 프로토타입 태그 (정규화된 경로)
};

inline vector<MODEL_COMBO> g_Models;


NS_END
