#pragma once

#include "Client_Defines.h"
#include "GameObject.h"
NS_BEGIN(INVEN_UI)
// ==================== MenuTab : 인벤토리 / 퀘스트 / 미니맵 ====================
constexpr f32_t TAB_LEFT = -100.f, TAB_TOP = 436.25f;
constexpr f32_t TAB_SIZE = 37.5f, TAB_STEP = 75.f;
constexpr float4_t COLOR_TAB_SELECTED = { 0.376f, 0.792f, 0.976f, 1.f };	// 선택된 메뉴탭 원

constexpr f32_t TAB_LINE_LEFT = -125.f, TAB_LINE_TOP = 387.5f;
constexpr f32_t TAB_LINE_WIDTH = 250.f, TAB_LINE_HEIGHT = 1.67f;
constexpr float4_t COLOR_TAB_LINE = { 1.f, 1.f, 1.f, 0.5f };

// ==================== 미니맵 ====================
constexpr f32_t MINIMAP_SIZE = 760.f;
constexpr f32_t MINIMAP_LEFT = -MINIMAP_SIZE * 0.5f;   // -380
constexpr f32_t MINIMAP_TOP = 375.f;
constexpr f32_t MINIMAP_PLAYER_W = 40.f, MINIMAP_PLAYER_H = 60.f;


//==================== 미니맵 비율 ====================
// 레벨별 { 배율 s, OX, OY } 
static const f32_t MINIMAP_DESC[4][3] = {
	{ 22.699f, 2045.0369f, -195.8963f }, // 0 BASE
	{  3.657f, 1396.6824f,  759.7086f }, // 1 ZEROZONE
	{  4.096f, 1148.4207f, 1062.8835f }, // 2 LAB_1
	{  4.096f, -370.4513f,  233.9225f }, // 3 LAB_2
};

constexpr f32_t FX = -0.49905f, FZ = 0.86658f;

// 미니맵 글자 위치
constexpr f32_t MINIMAP_TITLE_TOP = 350.f;


// ==================== 인벤 ====================
// 패널 : 왼쪽 장비와 가방을 감싸는 큰 판
constexpr f32_t PANEL_LEFT = -747.5f, PANEL_TOP = 303.75f, PANEL_WIDTH = 400.f, PANEL_HEIGHT = 678.75f;

// 장비 10칸 (2행 x 5열)
constexpr f32_t EQUIP_LEFT = -718.75f, EQUIP_TOP = 261.25f;
constexpr f32_t EQUIP_WIDTH = 56.25f, EQUIP_HEIGHT = 53.75f;
constexpr f32_t EQUIP_STEP_X = 72.5f, EQUIP_STEP_Y = 80.f;
constexpr int32_t EQUIP_COLS = 5;

// 빈 장비칸 아이콘
constexpr f32_t EQUIP_EMPTY_ICON_SIZE = 37.5f;
constexpr f32_t EQUIP_EMPTY_ICON_OFFSET_X = (EQUIP_WIDTH - EQUIP_EMPTY_ICON_SIZE) * 0.5f;
constexpr f32_t EQUIP_EMPTY_ICON_OFFSET_Y = (EQUIP_HEIGHT - EQUIP_EMPTY_ICON_SIZE) * 0.5f;
constexpr f32_t ALPHA_EQUIP_EMPTY_ICON = 0.2f;

// 가방 그리드
constexpr f32_t BAG_LEFT = -735.f, BAG_TOP = 42.5f;             
constexpr f32_t BAG_SIZE = 70.f;
constexpr f32_t BAG_STEP = 75.f;
constexpr int32_t BAG_COLS = 5;

// 장비 제목바 "장비" 
constexpr f32_t EQUIP_TITLE_LEFT = -741.875f, EQUIP_TITLE_TOP = 298.75f;
constexpr f32_t EQUIP_TITLE_WIDTH = 390.f, EQUIP_TITLE_HEIGHT = 28.f;

// 가방 헤더 "가방 (20/73)" 
constexpr f32_t BAG_HEADER_LEFT = -741.875f, BAG_HEADER_TOP = 97.f;
constexpr f32_t BAG_HEADER_WIDTH = 390.f, BAG_HEADER_HEIGHT = 50.f;
constexpr f32_t BAG_HEADER_TEXT_GAP = 5.f;	

// 가방 헤더 버튼 : 정리 (항상), 전부 창고에 보관
constexpr f32_t BAG_SORT_LEFT = -455.625f, BAG_STORE_ALL_LEFT = -554.375f, BAG_BUTTON_TOP = 87.f;
constexpr f32_t BAG_BUTTON_WIDTH = 93.75f, BAG_BUTTON_HEIGHT = 30.f, BAG_BUTTON_RADIUS = 7.5f;

constexpr f32_t ITEM_NAME_HEIGHT = 14.5f;
constexpr f32_t ITEM_NAME_RADIUS = 2.5f;

// 글자 크기
constexpr f32_t FONT_TITLE = 12.f;			
constexpr f32_t FONT_EQUIP_LABEL = 10.f;	
constexpr f32_t FONT_ITEM_NAME = 8.f;		

// 모서리를 둥글게 깎는 반지름
constexpr f32_t RADIUS = 10.f;

// 색상
constexpr float4_t COLOR_PANEL = { 0.196f, 0.349f, 0.471f, 0.2f };			
constexpr float4_t COLOR_SLOT_BG = { 0.f, 0.f, 0.f, 0.2f };					
constexpr float4_t COLOR_SLOT_FRAME = { 1.f, 1.f, 1.f, 0.3f };				
constexpr float4_t COLOR_SELECTED = { 1.f, 0.62f, 0.23f, 1.f };				
constexpr float4_t COLOR_HOVER = { 1.f, 1.f, 1.f, 0.08f };					
constexpr float4_t COLOR_PLACEABLE_GLOW = { 0.47f, 1.f, 0.62f, 0.35f };		
constexpr float4_t COLOR_PLACEABLE_LINE = { 1.f, 1.f, 1.f, 0.9f };			

constexpr float4_t COLOR_DURABILITY_BG = { 0.251f, 0.251f, 0.251f, 1.f };	
constexpr float4_t COLOR_DURABILITY_FILL = { 0.310f, 0.596f, 0.725f, 1.f };	
constexpr float4_t COLOR_TITLEBAR = { 0.f, 0.f, 0.f, 0.3f };				
constexpr float4_t COLOR_BUTTON = { 0.882f, 0.959f, 1.f, 1.f };				
constexpr float4_t COLOR_ITEM_NAME_BG = { 0.f, 0.f, 0.f, 0.75f };			

// 테두리 두께 
constexpr f32_t BORDER_FRAME = 1.f;			// 칸 테두리     
constexpr f32_t BORDER_SELECTED = 1.5f;		// 선택 테두리   
constexpr f32_t BORDER_PLACEABLE = 1.5f;    // 놓을 수 있는 칸

// 아이콘 알파
constexpr f32_t ALPHA_DRAG_SOURCE = 0.3f;   // 끌고 있는 아이템의 원래 칸
constexpr f32_t ALPHA_DRAGGED = 0.9f;		// 커서를 따라오는 아이콘

// ==================== 은행 / 현금 ====================
constexpr f32_t MONEY_TOP = 347.5f, MONEY_HEIGHT = 37.5f;			
constexpr f32_t CASH_RIGHT = -353.75f;
constexpr f32_t CASH_BASE_WIDTH = 60.f, BANK_BASE_WIDTH = 57.5f;
constexpr f32_t BANK_CASH_GAP = 2.5f;
constexpr f32_t MONEY_RADIUS = 6.5f;

constexpr int32_t ICON_BANK = 0, ICON_CASH = 1;
constexpr f32_t MONEY_ICON_SIZE = 37.5f;
constexpr f32_t MONEY_ICON_OFFSET_X = 10.f;			
constexpr f32_t MONEY_ICON_CENTER_Y = 328.75f;		

constexpr f32_t BANK_TEXT_OFFSET_X = 47.5f;			
constexpr f32_t CASH_TEXT_OFFSET_X = 50.f;			

constexpr f32_t FONT_MONEY = 17.f;					

constexpr float4_t COLOR_MONEY_BG = { 0.329f, 0.569f, 0.718f, 0.6f };

// ==================== 퀵슬롯 ====================
// 퀵슬롯 패널
constexpr f32_t QUICK_PANEL_LEFT = -236.25f, QUICK_PANEL_TOP = -264.5f, QUICK_PANEL_WIDTH = 472.5f, QUICK_PANEL_HEIGHT = 110.5f;

// 퀵슬롯 6칸
constexpr f32_t QUICK_LEFT = -231.25f, QUICK_TOP = -290.f;
constexpr f32_t QUICK_SIZE = 68.75f;
constexpr f32_t QUICK_STEP = 78.75f;
constexpr int32_t QUICK_COLS = 6;

// 번호 배지
constexpr f32_t QUICK_BADGE_SIZE = 20.f;

// ==================== 루팅 ====================
// 패널 : 왼쪽 패널과 좌우 대칭
constexpr f32_t LOOT_PANEL_LEFT = 346.875f, LOOT_PANEL_TOP = 303.75f, LOOT_PANEL_WIDTH = 400.f;
constexpr f32_t LOOT_PANEL_HEIGHT = 151.25f;

// 큰 제목 "모금함"
constexpr f32_t LOOT_TITLE_LEFT = 353.125f, LOOT_TITLE_CENTER_Y = 333.125f;

// 헤더 바
constexpr f32_t LOOT_HEADER_LEFT = 351.875f, LOOT_HEADER_TOP = 292.5f;
constexpr f32_t LOOT_HEADER_WIDTH = 390.f, LOOT_HEADER_HEIGHT = 50.f;

// 칸 : 5칸 1행 고정
constexpr f32_t LOOT_SLOT_LEFT = 361.875f;
constexpr f32_t LOOT_SLOT_TOP = 235.f;
constexpr f32_t LOOT_SIZE = 70.f, LOOT_STEP = 75.f;
constexpr int32_t LOOT_COLS = 5;

// ==================== 창고 ====================
// 패널 : 루팅과 같은 위치, 같은 너비
constexpr f32_t STORAGE_PANEL_LEFT = 346.875f, STORAGE_PANEL_TOP = 303.75f;
constexpr f32_t STORAGE_PANEL_WIDTH = 400.f, STORAGE_PANEL_HEIGHT = 646.25f;  

// 큰 제목 "창고 (410/910)"
constexpr f32_t STORAGE_TITLE_LEFT = 353.125f, STORAGE_TITLE_CENTER_Y = 333.125f;

// 카테고리 탭 9개 : 너비 31.1, 간격 4
constexpr f32_t STORAGE_TAB_LEFT = 351.875f, STORAGE_TAB_TOP = 298.75f;
constexpr f32_t STORAGE_TAB_WIDTH = 38.875f, STORAGE_TAB_HEIGHT = 40.f, STORAGE_TAB_STEP = 43.875f;
constexpr int32_t STORAGE_TAB_COUNT = 9;

// 헤더 바와 정리 버튼
constexpr f32_t STORAGE_HEADER_LEFT = 351.875f, STORAGE_HEADER_TOP = 247.5f;
constexpr f32_t STORAGE_HEADER_WIDTH = 390.f, STORAGE_HEADER_HEIGHT = 50.f;
constexpr f32_t STORAGE_SORT_LEFT = 638.125f, STORAGE_SORT_TOP = 237.5f;
constexpr f32_t STORAGE_SORT_WIDTH = 93.75f, STORAGE_SORT_HEIGHT = 30.f;

// 칸 : 5열 x 7행 = 한 페이지 35칸
constexpr f32_t STORAGE_LEFT = 361.875f, STORAGE_TOP = 190.f;
constexpr f32_t STORAGE_SIZE = 70.f, STORAGE_STEP = 75.f;
constexpr int32_t STORAGE_COLS = 5, STORAGE_ROWS = 7;

// 페이지 버튼 : 오른쪽 열 0~15, 왼쪽 열 16~25 (좌표는 버튼 중심)
constexpr f32_t STORAGE_PAGE_RIGHT_X = 329.375f, STORAGE_PAGE_LEFT_X = 294.375f;
constexpr f32_t STORAGE_PAGE_TOP_Y = 238.75f;     // 0번과 16번 버튼의 중심
constexpr f32_t STORAGE_PAGE_SIZE = 30.f, STORAGE_PAGE_STEP = 35.f;
constexpr int32_t STORAGE_PAGE_PER_COL = 16;

// W / S 키 안내 (중심)
constexpr f32_t STORAGE_KEY_X = 261.25f, STORAGE_KEY_W_Y = 217.5f, STORAGE_KEY_S_Y = 189.375f;

// ==================== 글자 위치 ====================
constexpr f32_t TEXT_EQUIP_TITLE_X = 70.625f, TEXT_EQUIP_TITLE_Y = 158.125f;		
constexpr f32_t TEXT_BAG_HEADER_X = 68.125f, TEXT_BAG_HEADER_Y = 370.5f;			
constexpr f32_t TEXT_LOOT_TITLE_X = 1153.125f, TEXT_LOOT_TITLE_Y = 101.25f;			
constexpr f32_t TEXT_LOOT_HEADER_X = 1161.875f, TEXT_LOOT_HEADER_Y = 175.f;			
constexpr f32_t TEXT_STORAGE_HEADER_X = 1161.875f, TEXT_STORAGE_HEADER_Y = 220.f;	

// 가운데 기준 (그릴 때 X - 글자 너비 / 2, Y - 글자 높이 / 2)
constexpr f32_t TEXT_EQUIP_LABEL_CX = 109.375f, TEXT_EQUIP_LABEL_Y = 244.0625f;		
constexpr f32_t TEXT_BAG_SORT_CX = 391.25f, TEXT_BAG_STORE_ALL_CX = 292.5f, TEXT_BAG_BUTTON_CY = 378.f;
constexpr f32_t TEXT_STORAGE_SORT_CX = 1485.f, TEXT_STORAGE_SORT_CY = 227.5f;	
constexpr f32_t TEXT_MONEY_CY = 121.25f;	



NS_END

NS_BEGIN(Client)

class CInven : public CGameObject
{
public:
	enum class INVEN_AREA { EQUIP, BAG, QUICK, LOOT, MENUTAB, OUTSIDE, END };
	enum class DRAG_STATE { IDLE, PRESSED, DRAGGING, END };
	struct SLOT_POS // 칸 하나를 {영역, 번호} 쌍으로 설정. ex) {EQUIP, 2} -> 장비 3번째 칸 == 근접무기
	{
		INVEN_AREA eArea = INVEN_AREA::END;
		int32_t    iIndex = -1;
		bool operator==(const SLOT_POS& r) const 
		{ 
			return eArea == r.eArea && iIndex == r.iIndex; 
		}
	};

private:
	CInven(ComPtr<ID3D11Device>pDevice, ComPtr<ID3D11DeviceContext>pContext);
public:
	~CInven() = default;

public:
	HRESULT		Initialize_Prototype() override;
	HRESULT		Initialize(void* pArg) override;
	void		Priority_Update(f32_t fDeltaTime)override;
	void		Update(f32_t fDeltaTime)override;
	void		Late_Update(f32_t fDeltaTime)override;
	HRESULT		Render() override;
	HRESULT		Render_Font();

	const		bool_t&		Is_Open() { return m_bOpen; }
	const		void		Set_LootOpen() { m_bOpen = true; m_bLootOpen = true; }
	const		void		Set_LootOpen(shared_ptr<vector<shared_ptr<ITEM>>> pLootItems, wstring_t strLootTag);
	const		void		Set_Open() { m_bOpen = true; }
	const		void		Set_Close() { m_bOpen = false; m_bLootOpen = false; }

	const shared_ptr<ITEM>& GetEquipSlot(EQUIP_SLOT eSlot) const
	{
		return m_pEquipSlots[ETOUI(eSlot)];
	}
	const shared_ptr<ITEM>& GetQuickSlot(QUICK_SLOT eSlot) const
	{
		return m_pQuickSlots[ETOUI(eSlot)];
	}

	EQUIP_SLOT								Get_ActiveSlot() { return m_eActiveSlot; }
	void									Set_ActiveSlot(EQUIP_SLOT eSlot);
	const shared_ptr<ITEM>&					Get_ActiveItem() { return m_pEquipSlots[ETOUI(m_eActiveSlot)]; }

	uint32_t								Get_BulletNum(BULLET_TYPE eType);

private:	
	ComPtr<ID3D11Buffer>					m_pVB = { nullptr };
	ComPtr<ID3D11Buffer>					m_pIB = { nullptr };
	uint32_t								m_iIndexCnt = {};
	
	shared_ptr<CVertexShader>				m_pVSCom;
	shared_ptr<CPixelShader>				m_pPSCom;
	shared_ptr<CTexture>					m_pIconTexCom;
	shared_ptr<CTexture>					m_pEquipIconTexCom;
	shared_ptr<CTexture>					m_pMoneyIconTexCom;
	shared_ptr<CTexture>					m_pMenuTabIconTexCom;
	shared_ptr<CTexture>					m_pMiniMapIconTexCom;
	shared_ptr<CTexture>					m_pMiniMapPlayerIconTexCom;

	
	ComPtr<ID3D11Buffer>					m_pInstanceVB;
	static constexpr uint32_t				m_iMaxInstance = 1024;
	vector<VTXUI_INSTANCE>					m_Instances;

	bool_t									m_bOpen = { false };
	bool_t									m_bLootOpen = { false };
	bool_t									m_bStorageOpen = { false };

	shared_ptr<ITEM>						m_pEquipSlots[ETOUI(EQUIP_SLOT::END)];
	shared_ptr<ITEM>						m_pQuickSlots[ETOUI(QUICK_SLOT::END)];
	vector<shared_ptr<ITEM>>				m_vecBackPack;
	vector<shared_ptr<ITEM>>				m_vecStorage;
	weak_ptr<vector<shared_ptr<ITEM>>>		m_pLootItems;

	uint32_t								m_iBank = {};
	uint32_t								m_iCash = {};

	wstring_t								m_strLootTag = {};

	typedef struct tagItemNumFonts {
		uint32_t		iNumItem;
		float4_t		FontPos;
	}ITEMNUMFONTS_DESC;
	typedef struct tagItemNameFonts {
		wstring			strNameItem;
		float4_t		FontPos;
	}ITEMNAMEFONTS_DESC;

	vector<ITEMNUMFONTS_DESC>						m_ItemNumFontDesc;
	vector<ITEMNAMEFONTS_DESC>						m_ItemNameFontDesc;

	EQUIP_SLOT						m_eActiveSlot = EQUIP_SLOT::GUN_1;

	DRAG_STATE						m_eDragState = { DRAG_STATE::IDLE };
	POINT							m_ptMouse = {};				// 마우스 위치 (직교 공간, 화면 중앙 원점, y 위쪽)
	SLOT_POS						m_tHoveredSlot = {};		// 마우스 아래의 슬롯 칸 정보
	SLOT_POS						m_tSelectedSlot = {};       // 클릭된 칸 (주황 테두리)
	SLOT_POS						m_tDraggedItemSlot = {};    // 집어 든 칸
	POINT							m_ptPress = {};             // 누른 위치

private:
	enum class MENUTAB { INVEN, QUEST, MAP };
	MENUTAB			m_eCurrentMenu = { MENUTAB::INVEN };

private:
	HRESULT							Ready_Components();
	HRESULT							Ready_InstanceBuffer();

	void							Build_Instances();
	void							Build_MenuTabInstances();
	void							Build_InventoryInstances();
	void							Build_MiniMapInstances();
	void							Build_QuestInstances();

	float4_t						Get_SlotRect(const SLOT_POS& t);
	shared_ptr<ITEM>&				Get_SlotItem(const SLOT_POS& t);	// 슬롯 정보로 아이템의 주소를 받아오는 함수

	void							Push_Rect(f32_t fLeft, f32_t fTop, f32_t fWidth, f32_t fHeight, float4_t vColor, f32_t fRadius = 0.f, f32_t fBorder = 0.f);// fBorder : 외곽선 두께
	void							Push_Bar(f32_t fLeft, f32_t fTop, f32_t fWidth, f32_t fHeight, f32_t fRatio, float4_t vBgColor, float4_t vFillColor, f32_t fRadius); 
	void							Push_Icon(f32_t fLeft, f32_t fTop, f32_t fWidth, f32_t fHeight, int32_t iIcon, f32_t fAlpha = 1.f);
	void							Push_EquipIcon(f32_t fLeft, f32_t fTop, f32_t fWidth, f32_t fHeight, int32_t iIconIndex, f32_t fAlpha);
	void							Push_MoneyIcon(f32_t fLeft, f32_t fTop, f32_t fWidth, f32_t fHeight, int32_t iIconIndex, f32_t fAlpha);
	void							Push_MenuTabIcon(f32_t fLeft, f32_t fTop, f32_t fWidth, f32_t fHeight, int32_t iIconIndex, f32_t fAlpha);
	void							Push_MiniMap(f32_t fLeft, f32_t fTop, f32_t fWidth, f32_t fHeight, int32_t iIconIndex, f32_t fAlpha);
	void							Push_MiniMapPlayerIcon(f32_t fLeft, f32_t fTop, f32_t fWidth, f32_t fHeight, int32_t iIconIndex, f32_t fAlpha);
	void							Push_ItemIcon(const float4_t& vRect, const shared_ptr<ITEM>& pItem, f32_t fAlpha);
	void							Push_Slot(const SLOT_POS& t);

	HRESULT							Render_InvenFont();
	HRESULT							Render_MiniMapFont();

	void							Find_Collided_TabBarSlot(POINT pt);
	SLOT_POS						Find_Collided_InventorySlot(POINT pt);
	static bool_t					Is_InRect(POINT pt, const float4_t& vRect);
	static bool_t					Is_Slot(const SLOT_POS& t);

	void							Update_DragState();												// 드래그 상태 머신 + 선택된 아이템 정보 + 위치 저장
	void							Drop(const SLOT_POS& tSrcSlot, const SLOT_POS& tDstSlot);		// 놓기 

	bool_t							CanPlace(const shared_ptr<ITEM>& pItem, const SLOT_POS& tDstSlot);

public:
	static shared_ptr<CInven>		Create(ComPtr<ID3D11Device>pDevice, ComPtr<ID3D11DeviceContext>pContext);
	shared_ptr<CPrototype>			Clone(void* pArg) override;
};

NS_END