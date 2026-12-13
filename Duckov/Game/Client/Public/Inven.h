#pragma once

#include "Client_Defines.h"
#include "GameObject.h"
NS_BEGIN(INVEN_UI)
// 위치 좌표 : 직교 공간 (화면 중앙 원점, x 오른쪽, y 위쪽, 1 = 1px). LEFT/TOP 은 사각형의 왼쪽 변 x, 위쪽 변 y
// ==================== 인벤 ====================
// 패널 : 왼쪽 장비와 가방을 감싸는 큰 판
constexpr f32_t PANEL_LEFT = -598.f, PANEL_TOP = 243.f, PANEL_WIDTH = 320.f, PANEL_HEIGHT = 543.f;

// 장비 10칸 (2행 x 5열)
constexpr f32_t EQUIP_LEFT = -575.f, EQUIP_TOP = 209.f;         
constexpr f32_t EQUIP_WIDTH = 45.f, EQUIP_HEIGHT = 43.f;      
constexpr f32_t EQUIP_STEP_X = 58.f, EQUIP_STEP_Y = 64.f;     
constexpr int32_t EQUIP_COLS = 5;

// 가방 그리드
constexpr f32_t BAG_LEFT = -588.f, BAG_TOP = 34.f;             
constexpr f32_t BAG_SIZE = 56.f;
constexpr f32_t BAG_STEP = 60.f;
constexpr int32_t BAG_COLS = 5;

// 장비 제목바 "장비" : 패널 안쪽 맨 위
constexpr f32_t EQUIP_TITLE_LEFT = -593.5f, EQUIP_TITLE_TOP = 239.f;
constexpr f32_t EQUIP_TITLE_WIDTH = 312.f, EQUIP_TITLE_HEIGHT = 22.4f;

// 장비 칸 이름 "총기", "머리" ... : 아이콘 바로 아래, 너비는 EQUIP_WIDTH, 글자는 가운데(가로) / 위(세로) 정렬
constexpr f32_t EQUIP_LABEL_OFFSET_Y = 44.25f;	// 칸 top 에서 라벨 top 까지 (아이콘 43.25 + 간격 1)
constexpr f32_t EQUIP_LABEL_HEIGHT = 15.75f;

// 가방 헤더 "가방 (20/73)" : 장비 칸 아래, 가방 칸 바로 위
constexpr f32_t BAG_HEADER_LEFT = -593.5f, BAG_HEADER_TOP = 77.6f;
constexpr f32_t BAG_HEADER_WIDTH = 312.f, BAG_HEADER_HEIGHT = 40.f;
constexpr f32_t BAG_HEADER_TEXT_GAP = 4.f;		// "가방" 과 "(20/73)" 사이

// 가방 헤더 버튼 : 정리 (항상), 전부 창고에 보관 (창고 열렸을 때만)
constexpr f32_t BAG_SORT_LEFT = -364.5f, BAG_STORE_ALL_LEFT = -443.5f, BAG_BUTTON_TOP = 69.6f;
constexpr f32_t BAG_BUTTON_WIDTH = 75.f, BAG_BUTTON_HEIGHT = 24.f, BAG_BUTTON_RADIUS = 6.f;

// 아이템 이름표 "콜라" : 칸 오른쪽 아래에 붙음. 너비 = 글자 너비 + 4 (최대 칸 너비, 넘치면 ...)
constexpr f32_t ITEM_NAME_HEIGHT = 11.6f;
constexpr f32_t ITEM_NAME_RADIUS = 2.f;

// 글자 크기
constexpr f32_t FONT_TITLE = 12.f;			// "장비", "가방", "(20/73)"
constexpr f32_t FONT_EQUIP_LABEL = 10.f;	// "총기" (원작은 자동 크기 6 ~ 10)
constexpr f32_t FONT_ITEM_NAME = 8.f;		// "콜라"

// 모서리를 둥글게 깎는 반지름
constexpr f32_t RADIUS = 8.f;

// 색상
constexpr float4_t COLOR_PANEL = { 0.196f, 0.349f, 0.471f, 0.2f };			// 패널 판
constexpr float4_t COLOR_SLOT_BG = { 0.f, 0.f, 0.f, 0.2f };					// 칸 바탕      
constexpr float4_t COLOR_SLOT_FRAME = { 1.f, 1.f, 1.f, 0.3f };				// 칸 테두리 
constexpr float4_t COLOR_SELECTED = { 1.f, 0.62f, 0.23f, 1.f };				// 선택 테두리  
constexpr float4_t COLOR_HOVER = { 1.f, 1.f, 1.f, 0.08f };					// 호버   
constexpr float4_t COLOR_PLACEABLE_GLOW = { 0.47f, 1.f, 0.62f, 0.35f };		// 놓을 수 있는 칸 안쪽 배경
constexpr float4_t COLOR_PLACEABLE_LINE = { 1.f, 1.f, 1.f, 0.9f };			// 놓을 수 있는 칸 테두리

constexpr float4_t COLOR_DURABILITY_BG = { 0.251f, 0.251f, 0.251f, 1.f };			// 내구도 배경
constexpr float4_t COLOR_DURABILITY_FILL = { 0.310f, 0.596f, 0.725f, 1.f };			// 내구도 채움
constexpr float4_t COLOR_TITLEBAR = { 0.f, 0.f, 0.f, 0.3f };				// 제목바, 헤더 (원작 0.62 는 불투명 남색 패널 기준이라 반투명 패널에 맞춰 낮춤)
constexpr float4_t COLOR_BUTTON = { 0.882f, 0.959f, 1.f, 1.f };				// 정리 / 전부 보관 버튼
constexpr float4_t COLOR_ITEM_NAME_BG = { 0.f, 0.f, 0.f, 0.75f };			// 아이템 이름표 바탕

// 테두리 두께 
constexpr f32_t BORDER_FRAME = 1.f;			// 칸 테두리     
constexpr f32_t BORDER_SELECTED = 1.5f;		// 선택 테두리   
constexpr f32_t BORDER_PLACEABLE = 1.5f;    // 놓을 수 있는 칸

// 아이콘 알파
constexpr f32_t ALPHA_DRAG_SOURCE = 0.3f;   // 끌고 있는 아이템의 원래 칸
constexpr f32_t ALPHA_DRAGGED = 0.9f;		// 커서를 따라오는 아이콘

// ==================== 퀵슬롯 ====================
// 퀵슬롯 패널
constexpr f32_t QUICK_PANEL_LEFT = -189.f, QUICK_PANEL_TOP = -211.6f, QUICK_PANEL_WIDTH = 378.f, QUICK_PANEL_HEIGHT = 88.4f;

// 퀵슬롯 6칸
constexpr f32_t QUICK_LEFT = -185.f, QUICK_TOP = -232.f;
constexpr f32_t QUICK_SIZE = 55.f;
constexpr f32_t QUICK_STEP = 63.f;
constexpr int32_t QUICK_COLS = 6;

// 번호 배지
constexpr f32_t QUICK_BADGE_SIZE = 16.f;

// ==================== 루팅 ====================
// 패널 : 왼쪽 패널과 좌우 대칭
constexpr f32_t LOOT_PANEL_LEFT = 277.5f, LOOT_PANEL_TOP = 243.f, LOOT_PANEL_WIDTH = 320.f;
constexpr f32_t LOOT_PANEL_HEIGHT = 121.f;	// 5칸 1행 고정 : 61 (여백 + 헤더) + LOOT_STEP

// 큰 제목 "모금함"
constexpr f32_t LOOT_TITLE_LEFT = 282.5f, LOOT_TITLE_CENTER_Y = 266.5f;

// 헤더 바
constexpr f32_t LOOT_HEADER_LEFT = 281.5f, LOOT_HEADER_TOP = 234.f;
constexpr f32_t LOOT_HEADER_WIDTH = 312.f, LOOT_HEADER_HEIGHT = 40.f;

// 칸 : 5칸 1행 고정
constexpr f32_t LOOT_SLOT_LEFT = 289.5f;
constexpr f32_t LOOT_SLOT_TOP = 188.f;
constexpr f32_t LOOT_SIZE = 56.f, LOOT_STEP = 60.f;
constexpr int32_t LOOT_COLS = 5;

// ==================== 창고 ====================
// 패널 : 루팅과 같은 위치, 같은 너비
constexpr f32_t STORAGE_PANEL_LEFT = 277.5f, STORAGE_PANEL_TOP = 243.f;
constexpr f32_t STORAGE_PANEL_WIDTH = 320.f, STORAGE_PANEL_HEIGHT = 517.f;   // 아래 끝 -274

// 큰 제목 "창고 (410/910)"
constexpr f32_t STORAGE_TITLE_LEFT = 282.5f, STORAGE_TITLE_CENTER_Y = 266.5f;

// 카테고리 탭 9개 : 너비 31.1, 간격 4
constexpr f32_t STORAGE_TAB_LEFT = 281.5f, STORAGE_TAB_TOP = 239.f;
constexpr f32_t STORAGE_TAB_WIDTH = 31.1f, STORAGE_TAB_HEIGHT = 32.f, STORAGE_TAB_STEP = 35.1f;
constexpr int32_t STORAGE_TAB_COUNT = 9;

// 헤더 바와 정리 버튼
constexpr f32_t STORAGE_HEADER_LEFT = 281.5f, STORAGE_HEADER_TOP = 198.f;
constexpr f32_t STORAGE_HEADER_WIDTH = 312.f, STORAGE_HEADER_HEIGHT = 40.f;
constexpr f32_t STORAGE_SORT_LEFT = 510.5f, STORAGE_SORT_TOP = 190.f;
constexpr f32_t STORAGE_SORT_WIDTH = 75.f, STORAGE_SORT_HEIGHT = 24.f;

// 칸 : 5열 x 7행 = 한 페이지 35칸
constexpr f32_t STORAGE_LEFT = 289.5f, STORAGE_TOP = 152.f;
constexpr f32_t STORAGE_SIZE = 56.f, STORAGE_STEP = 60.f;
constexpr int32_t STORAGE_COLS = 5, STORAGE_ROWS = 7;

// 페이지 버튼 : 오른쪽 열 0~15, 왼쪽 열 16~25 (좌표는 버튼 중심)
constexpr f32_t STORAGE_PAGE_RIGHT_X = 263.5f, STORAGE_PAGE_LEFT_X = 235.5f;
constexpr f32_t STORAGE_PAGE_TOP_Y = 191.f;     // 0번과 16번 버튼의 중심
constexpr f32_t STORAGE_PAGE_SIZE = 24.f, STORAGE_PAGE_STEP = 28.f;
constexpr int32_t STORAGE_PAGE_PER_COL = 16;

// W / S 키 안내 (중심)
constexpr f32_t STORAGE_KEY_X = 209.f, STORAGE_KEY_W_Y = 174.f, STORAGE_KEY_S_Y = 151.5f;

// ==================== 글자 위치 (윈도우 좌표 : 왼쪽 위 원점, y 아래로 +, Draw_Font 에 바로 사용) ====================
// 왼쪽 위 기준. 세로 가운데 정렬인 헤더 글자는 글자 높이 12px 기준으로 계산
constexpr f32_t TEXT_EQUIP_TITLE_X = 56.5f, TEXT_EQUIP_TITLE_Y = 126.5f;			// "장비"
constexpr f32_t TEXT_BAG_HEADER_X = 54.5f, TEXT_BAG_HEADER_Y = 296.4f;			// "가방" ("(20/73)" 은 X + 글자 너비 + BAG_HEADER_TEXT_GAP)
constexpr f32_t TEXT_LOOT_TITLE_X = 922.5f, TEXT_LOOT_TITLE_Y = 81.f;			// 큰 제목 "모금함" / "창고" (25px 기준, 세로 가운데 93.5)
constexpr f32_t TEXT_LOOT_HEADER_X = 929.5f, TEXT_LOOT_HEADER_Y = 140.f;		// 루팅 헤더 바 "모금함 (2/4)"
constexpr f32_t TEXT_STORAGE_HEADER_X = 929.5f, TEXT_STORAGE_HEADER_Y = 176.f;	// 창고 헤더 바 "창고 (410/910)"

// 가운데 기준 (그릴 때 X - 글자 너비 / 2, Y - 글자 높이 / 2)
constexpr f32_t TEXT_EQUIP_LABEL_CX = 87.5f, TEXT_EQUIP_LABEL_Y = 195.25f;		// 장비 칸 이름 0행 0열 (Y 는 위 기준), 열마다 + EQUIP_STEP_X, 행마다 + EQUIP_STEP_Y
constexpr f32_t TEXT_BAG_SORT_CX = 313.f, TEXT_BAG_STORE_ALL_CX = 234.f, TEXT_BAG_BUTTON_CY = 302.4f;	// 가방 "정리", "전부 창고에 보관"
constexpr f32_t TEXT_STORAGE_SORT_CX = 1188.f, TEXT_STORAGE_SORT_CY = 182.f;	// 창고 "정리"

NS_END

NS_BEGIN(Client)

class CInven : public CGameObject
{
public:
	enum class INVEN_AREA { EQUIP, BAG, QUICK, LOOT, OUTSIDE, END };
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

	EQUIP_SLOT					Get_ActiveSlot() { return m_eActiveSlot; }
	void						Set_ActiveSlot(EQUIP_SLOT eSlot);
	const shared_ptr<ITEM>&		Get_ActiveItem() { return m_pEquipSlots[ETOUI(m_eActiveSlot)]; }

private:	
	ComPtr<ID3D11Buffer>		m_pVB = { nullptr };
	ComPtr<ID3D11Buffer>		m_pIB = { nullptr };
	uint32_t					m_iIndexCnt = {};
	
	shared_ptr<CVertexShader>   m_pVSCom;
	shared_ptr<CPixelShader>    m_pPSCom;
	shared_ptr<CTexture>        m_pIconTexCom;

	
	ComPtr<ID3D11Buffer>        m_pInstanceVB;
	static constexpr uint32_t   m_iMaxInstance = 1024;
	vector<VTXUI_INSTANCE>      m_Instances;

	bool_t						m_bOpen = { false };
	bool_t						m_bLootOpen = { false };
	bool_t						m_bStorageOpen = { false };

	shared_ptr<ITEM>						m_pEquipSlots[ETOUI(EQUIP_SLOT::END)];
	shared_ptr<ITEM>						m_pQuickSlots[ETOUI(QUICK_SLOT::END)];
	vector<shared_ptr<ITEM>>				m_vecBackPack;
	vector<shared_ptr<ITEM>>				m_vecStorage;
	weak_ptr<vector<shared_ptr<ITEM>>>		m_pLootItems;

	wstring_t								m_strLootTag = {};


	EQUIP_SLOT					m_eActiveSlot = EQUIP_SLOT::GUN_1;

	DRAG_STATE					m_eDragState = { DRAG_STATE::IDLE };
	POINT						m_ptMouse = {};				// 마우스 위치 (직교 공간, 화면 중앙 원점, y 위쪽)
	SLOT_POS					m_tHoveredSlot = {};		// 마우스 아래의 슬롯 칸 정보
	SLOT_POS					m_tSelectedSlot = {};       // 클릭된 칸 (주황 테두리)
	SLOT_POS					m_tDraggedItemSlot = {};    // 집어 든 칸
	POINT						m_ptPress = {};             // 누른 위치 (4px 판정용)

private:
	HRESULT						Ready_Components();
	HRESULT						Ready_InstanceBuffer();
	void						Build_Instances();

	float4_t					Get_SlotRect(const SLOT_POS& t);
	shared_ptr<ITEM>&			Get_SlotItem(const SLOT_POS& t);	// 슬롯 정보로 아이템의 주소를 받아오는 함수

	void						Push_Rect(f32_t fLeft, f32_t fTop, f32_t fWidth, f32_t fHeight, float4_t vColor, f32_t fRadius = 0.f, f32_t fBorder = 0.f);// fBorder : 외곽선 두께
	void						Push_Bar(f32_t fLeft, f32_t fTop, f32_t fWidth, f32_t fHeight, f32_t fRatio, float4_t vBgColor, float4_t vFillColor, f32_t fRadius); 
	void						Push_Icon(f32_t fLeft, f32_t fTop, f32_t fWidth, f32_t fHeight, int32_t iIcon, f32_t fAlpha = 1.f);
	void						Push_ItemIcon(const float4_t& vRect, const shared_ptr<ITEM>& pItem, f32_t fAlpha);
	void						Push_Slot(const SLOT_POS& t);

	SLOT_POS					Find_CollidedSlot(POINT pt);
	static bool_t				Is_InRect(POINT pt, const float4_t& vRect);
	static bool_t				Is_Slot(const SLOT_POS& t);

	void						Update_DragState();												// 드래그 상태 머신 + 선택된 아이템 정보 + 위치 저장
	void						Drop(const SLOT_POS& tSrcSlot, const SLOT_POS& tDstSlot);		// 놓기 

	bool_t						CanPlace(const shared_ptr<ITEM>& pItem, const SLOT_POS& tDstSlot);

public:
	static shared_ptr<ITEM> Make_Item(shared_ptr<ITEM> pItem, ITEM_TYPE eType, const wchar_t* pName,
		ITEM_ID eID, int32_t iQuality,
		int32_t iCount = 1, int32_t iMaxStack = 1,
		f32_t fMaxDurability = 0.f, f32_t fDurability = -1.f)
	{
		pItem->eItemType = eType;
		pItem->strItemName = pName;
		pItem->iTypeID = ETOI(eID);
		pItem->iQuality = iQuality;
		pItem->iCount = iCount;
		pItem->iMaxStack = iMaxStack;
		pItem->bStackable = iMaxStack > 1;

		pItem->fMaxDurability = fMaxDurability;
		pItem->fDurability = (fDurability < 0.f) ? fMaxDurability : fDurability;
		return pItem;
	}

public:
	static shared_ptr<CInven>		Create(ComPtr<ID3D11Device>pDevice, ComPtr<ID3D11DeviceContext>pContext);
	shared_ptr<CPrototype>			Clone(void* pArg) override;
};

NS_END