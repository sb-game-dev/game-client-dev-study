#include "Inven.h"
#include "Client_Func.h"

using namespace INVEN_UI;


CInven::CInven(ComPtr<ID3D11Device>pDevice, ComPtr<ID3D11DeviceContext>pContext)
	: CGameObject{pDevice,pContext}
{
	
}


HRESULT CInven::Initialize_Prototype()
{
	if (FAILED(__super::Initialize_Prototype()))
		return E_FAIL;
	VTXNORM vertices[] =
	{
		{ float3_t(-0.5f, -0.5f, 0.f), float3_t(0.f, 0.f, -1.f), float2_t(0.f, 1.f) },
		{ float3_t(-0.5f, +0.5f, 0.f), float3_t(0.f, 0.f, -1.f), float2_t(0.f, 0.f) },
		{ float3_t(+0.5f, +0.5f, 0.f), float3_t(0.f, 0.f, -1.f), float2_t(1.f, 0.f) },
		{ float3_t(+0.5f, -0.5f, 0.f), float3_t(0.f, 0.f, -1.f), float2_t(1.f, 1.f) },
	};

	// 정점 버퍼 생성
	D3D11_BUFFER_DESC   VBDesc{};
	VBDesc.ByteWidth = sizeof(vertices);
	VBDesc.Usage = D3D11_USAGE_IMMUTABLE;
	VBDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;

	D3D11_SUBRESOURCE_DATA  VBData{};
	VBData.pSysMem = vertices;
	if (FAILED(m_pDevice->CreateBuffer(&VBDesc, &VBData, &m_pVB)))
		return E_FAIL;
	// 인덱스 정보
	UINT indices[] = {
		0, 1, 2,
		0, 2, 3,
	};

	// 인덱스 버퍼 생성
	D3D11_BUFFER_DESC IBDesc{};
	IBDesc.ByteWidth = sizeof(indices);
	IBDesc.Usage = D3D11_USAGE_IMMUTABLE;
	IBDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;

	D3D11_SUBRESOURCE_DATA IBData{};
	IBData.pSysMem = indices;
	m_iIndexCnt = size(indices);
	if (FAILED(m_pDevice->CreateBuffer(&IBDesc, &IBData, &m_pIB)))
		return E_FAIL;
	return S_OK;
}

HRESULT CInven::Initialize(void* pArg)
{
	if (FAILED(__super::Initialize(pArg)))
		return E_FAIL;

	m_vecBackPack.resize(25);
	m_vecStorage.resize(100);
	if (FAILED(Ready_Components()))
		return E_FAIL;
	if (FAILED(Ready_InstanceBuffer()))
		return E_FAIL;
	
	// 테스트용
	// 가방
	m_vecBackPack[0] = Make_Item(make_shared<ITEM>(), ITEM_TYPE::BULLET, L"S-일반 탄환", ITEM_ID::BULLET_SMG_NORMAL, 2, 20, 320);
	m_vecBackPack[1] = Make_Item(make_shared<ITEM>(), ITEM_TYPE::MEDICAL, L"소형 구급상자", ITEM_ID::FIRSTAIDKIT_S, 2,1,1,10,10);
	m_vecBackPack[2] = Make_Item(make_shared<ITEM>(), ITEM_TYPE::FOOD, L"생수", ITEM_ID::WATER, 2);
	m_vecBackPack[3] = Make_Item(make_shared<ITEM>(), ITEM_TYPE::BULLET, L"S-일반 탄환", ITEM_ID::BULLET_SMG_NORMAL, 2, 300, 320);
	m_vecBackPack[3] = Make_Item(make_shared<ITEM>(), ITEM_TYPE::BULLET, L"S-일반 탄환", ITEM_ID::BULLET_SMG_NORMAL, 2, 300, 320);
	m_vecBackPack[4] = Make_Item(make_shared<ITEM>(), ITEM_TYPE::MEDICAL, L"지혈 붕대", ITEM_ID::BANDAGE, 1, 2, 3);

	auto pHelmet = make_shared<ARMOR>();
	pHelmet->eSlot = ARMOR_SLOT::HEAD;
	m_vecBackPack[5] = Make_Item(pHelmet, ITEM_TYPE::ARMOR, TEXT("구식 철모"), ITEM_ID::HELMATLV2, 2, 1, 1, 100, 50);
	m_vecBackPack[5]->strModelPath = Proto::Model_Helmet_LV2;


	auto pVest = make_shared<ARMOR>();
	pVest->eSlot = ARMOR_SLOT::BODY;
	m_vecBackPack[6] = Make_Item(pVest, ITEM_TYPE::ARMOR, TEXT("Lv.2 방탄복"), ITEM_ID::ARMORLV2, 2, 1, 1, 100, 100);
	m_vecBackPack[6]->strModelPath = Proto::Model_Armor_LV2;

	m_vecBackPack[7] = Make_Item(make_shared<GUN>(), ITEM_TYPE::GUN, TEXT("PM"), ITEM_ID::PST_PM_NORMAL, 1, 1, 1, 100, 100);
	m_vecBackPack[7]->strModelPath = Proto::Model_Weapon_PM;

	m_vecBackPack[8] = Make_Item(make_shared<ITEM>(), ITEM_TYPE::TOTEM, L"토템: 갑옷 I", ITEM_ID::TOTEM_ARMOR, 1, 1, 1);

	m_vecBackPack[9] = Make_Item(make_shared<GUN>(), ITEM_TYPE::GUN, TEXT("M700"), ITEM_ID::SNIPER_M700_NORMAL, 1, 1, 1, 100, 45);
	m_vecBackPack[9]->strModelPath = Proto::Model_Weapon_M700;

	m_vecBackPack[10] = Make_Item(make_shared<ITEM>(), ITEM_TYPE::MELEE, TEXT("전투 도끼"), ITEM_ID::AXE, 1, 1, 1, 100, 45);
	m_vecBackPack[10]->strModelPath = Proto::Model_Weapon_Axe;

	auto pHelmet2 = make_shared<ARMOR>();
	pHelmet2->eSlot = ARMOR_SLOT::HEAD;
	m_vecBackPack[11] = Make_Item(pHelmet2, ITEM_TYPE::ARMOR, TEXT("특공대 헬멧"), ITEM_ID::HELMATLV3, 2, 1, 1, 100, 50);
	m_vecBackPack[11]->strModelPath = Proto::Model_Helmet_LV3;

	auto pVest2 = make_shared<ARMOR>();
	pVest2->eSlot = ARMOR_SLOT::BODY;
	m_vecBackPack[12] = Make_Item(pVest2, ITEM_TYPE::ARMOR, TEXT("Lv.3 방탄복"), ITEM_ID::ARMORLV3, 2, 1, 1, 100, 45);
	m_vecBackPack[12]->strModelPath = Proto::Model_Armor_LV3;

	m_vecBackPack[13] = Make_Item(make_shared<ITEM>(), ITEM_TYPE::HEADSET, TEXT("헤드셋 Lv1"), ITEM_ID::HEADSETLV1, 1);
	m_vecBackPack[13]->strModelPath = Proto::Model_Headset_LV0;

	m_vecBackPack[14] = Make_Item(make_shared<ITEM>(), ITEM_TYPE::HEADSET, TEXT("헤드셋 Lv2"), ITEM_ID::HEADSETLV2, 1);
	m_vecBackPack[14]->strModelPath = Proto::Model_Headset_LV1;

	m_vecBackPack[15] = Make_Item(make_shared<ITEM>(), ITEM_TYPE::FACEMASK, TEXT("파리 안경"), ITEM_ID::FACEMASK_FLY_EYE, 1);
	m_vecBackPack[15]->strModelPath = Proto::Model_FaceMask_FlyMask;

	m_vecBackPack[16] = Make_Item(make_shared<ITEM>(), ITEM_TYPE::FACEMASK, TEXT("방독 마스크"), ITEM_ID::GASMASK_01, 1);
	m_vecBackPack[16]->strModelPath = Proto::Model_FaceMask_GasMask;

	m_vecBackPack[17] = Make_Item(make_shared<ITEM>(), ITEM_TYPE::FACEMASK, TEXT("T-7 열화상 조준경"), ITEM_ID::THERMALVISIONGOGGLES, 1);
	m_vecBackPack[17]->strModelPath = Proto::Model_FaceMask_NightVision;


	// 장비 칸
	m_pEquipSlots[ETOI(EQUIP_SLOT::GUN_1)] = Make_Item(make_shared<GUN>(), ITEM_TYPE::GUN, TEXT("AK-74U"), ITEM_ID::S_AK74_LV_2, 2, 1, 1, 100, 45);
	m_pEquipSlots[ETOI(EQUIP_SLOT::GUN_1)]->strModelPath = Proto::Model_Weapon_AK47;

	m_pEquipSlots[ETOI(EQUIP_SLOT::BACKPACK)] = Make_Item(make_shared<BACKPACK>(), ITEM_TYPE::BACKPACK, TEXT("여행 가방"), ITEM_ID::BACKPACKLV3, 3);
	m_pEquipSlots[ETOI(EQUIP_SLOT::BACKPACK)]->strModelPath = Proto::Model_BackPack_LV3;

	return S_OK;
}

void CInven::Priority_Update(f32_t fDeltaTime)
{
	__super::Priority_Update(fDeltaTime);
}

void CInven::Update(f32_t fDeltaTime)
{
	__super::Update(fDeltaTime);  
	if (CGameInstance::Get().Key_Down(DIK_TAB) || CGameInstance::Get().Key_Down(DIK_ESCAPE))
	{
		m_bOpen = !m_bOpen;
		m_eCurrentMenu = CInven::MENUTAB::INVEN;
		if (false == m_bOpen)
		{
			m_bLootOpen = false;
			m_bStorageOpen = false;
			m_pLootItems.reset();
		}
		m_eDragState = DRAG_STATE::IDLE;
	}
	else if(CGameInstance::Get().Key_Down(DIK_M))
	{
		m_bOpen = !m_bOpen;
		m_eCurrentMenu = CInven::MENUTAB::MAP;
		if (false == m_bOpen)
		{
			m_bLootOpen = false;
			m_bStorageOpen = false;
			m_pLootItems.reset();
		}
		m_eDragState = DRAG_STATE::IDLE;
	}
	if (false == m_bOpen)
	{
		CGameInstance::Get().SetBlurUse(false);
		m_tHoveredSlot = {};
		return;
	}
	CGameInstance::Get().SetBlurUse(true);

	// 마우스는 뷰포트 좌표(좌상단 원점, y 아래) -> UI와 같은 직교 공간(화면 중앙 원점, y 위)으로 변환
	POINT ptMouse = CGameInstance::Get().Get_MousePos();
	m_ptMouse = { ptMouse.x - (LONG)(g_iWinSizeX / 2), (LONG)(g_iWinSizeY / 2) - ptMouse.y };
	
	Find_Collided_TabBarSlot(m_ptMouse);
	switch (m_eCurrentMenu)
	{
	case Client::CInven::MENUTAB::INVEN:
		m_tHoveredSlot = Find_Collided_InventorySlot(m_ptMouse);
		Update_DragState();
		break;
	case Client::CInven::MENUTAB::QUEST:
		break;
	case Client::CInven::MENUTAB::MAP:
		break;
	default:
		break;
	}
}

void CInven::Late_Update(f32_t fDeltaTime)
{
	__super::Late_Update(fDeltaTime);
	if (m_bOpen)
		CGameInstance::Get().Add_RenderGroup(RENDERID::ALPHA_UI, dynamic_pointer_cast<CGameObject>(shared_from_this()));
}

HRESULT CInven::Render()
{
	Build_Instances();

	if (m_Instances.empty())
		return S_OK;
	uint32_t iCount = min((uint32_t)m_Instances.size(), m_iMaxInstance);

	D3D11_MAPPED_SUBRESOURCE tMapped{};
	if (FAILED(m_pContext->Map(m_pInstanceVB.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &tMapped)))
		return E_FAIL;
	memcpy(tMapped.pData, m_Instances.data(), sizeof(VTXUI_INSTANCE) * iCount);
	m_pContext->Unmap(m_pInstanceVB.Get(), 0);

	ID3D11Buffer* pVBs[] = { m_pVB.Get(), m_pInstanceVB.Get() };
	uint32_t iStrides[] = { sizeof(VTXNORM), sizeof(VTXUI_INSTANCE) };
	uint32_t iOffsets[] = { 0, 0 };
	m_pContext->IASetVertexBuffers(0, 2, pVBs, iStrides, iOffsets);
	m_pContext->IASetIndexBuffer(m_pIB.Get(), DXGI_FORMAT_R32_UINT, 0);
	m_pContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	if (FAILED(m_pVSCom->Begin()))
		return E_FAIL;

	if (FAILED(m_pPSCom->Begin()))
		return E_FAIL;

	if (FAILED(m_pIconTexCom->Set_TexturePS(0, 0)))
		return E_FAIL;
	if (FAILED(m_pEquipIconTexCom->Set_TexturePS(0, 2)))
		return E_FAIL;
	if (FAILED(m_pMoneyIconTexCom->Set_TexturePS(0, 3)))
		return E_FAIL;
	if (FAILED(m_pMenuTabIconTexCom->Set_TexturePS(0, 4)))
		return E_FAIL;
	if (FAILED(m_pMiniMapIconTexCom->Set_TexturePS(0, 5)))
		return E_FAIL;
	if (FAILED(m_pMiniMapPlayerIconTexCom->Set_TexturePS(0, 6)))
		return E_FAIL;

	m_pContext->DrawIndexedInstanced(m_iIndexCnt, iCount, 0, 0, 0);

	if (FAILED(Render_Font()))
		return E_FAIL;
	return S_OK;
}

HRESULT CInven::Render_Font()
{
	switch (m_eCurrentMenu)
	{
	case Client::CInven::MENUTAB::INVEN:
		return Render_InvenFont();
	case Client::CInven::MENUTAB::QUEST:
		break;
	case Client::CInven::MENUTAB::MAP:
		break;
	default:
		break;
	}
	return S_OK;
}

const void CInven::Set_LootOpen(shared_ptr<vector<shared_ptr<ITEM>>> pLootItems, wstring_t strLootTag)
{
	m_bOpen = true; 
	m_bLootOpen = true;
	m_pLootItems = pLootItems;
	m_strLootTag = strLootTag;
}

void CInven::Set_ActiveSlot(EQUIP_SLOT eSlot)
{
	if (eSlot <= EQUIP_SLOT::MELEE)
	{
		m_eActiveSlot = eSlot;
	}
}

float4_t CInven::Get_SlotRect(const SLOT_POS& t)
{
	if (t.eArea == INVEN_AREA::BAG)
		return { BAG_LEFT + (t.iIndex % BAG_COLS) * BAG_STEP,
				 BAG_TOP - (t.iIndex / BAG_COLS) * BAG_STEP,
				 BAG_SIZE,
				 BAG_SIZE };

	if (t.eArea == INVEN_AREA::EQUIP)
		return { EQUIP_LEFT + (t.iIndex % EQUIP_COLS) * EQUIP_STEP_X,
				 EQUIP_TOP - (t.iIndex / EQUIP_COLS) * EQUIP_STEP_Y,
				 EQUIP_WIDTH,
				 EQUIP_HEIGHT };

	if (t.eArea == INVEN_AREA::QUICK)
		return { QUICK_LEFT + (t.iIndex % QUICK_COLS) * QUICK_STEP,
				 QUICK_TOP,
				 QUICK_SIZE,
				 QUICK_SIZE };

	if (t.eArea == INVEN_AREA::LOOT)
		return { LOOT_SLOT_LEFT + (t.iIndex % LOOT_COLS) * LOOT_STEP,
				 LOOT_SLOT_TOP - (t.iIndex / LOOT_COLS) * LOOT_STEP,
				 LOOT_SIZE,
				 LOOT_SIZE };

	if (t.eArea == INVEN_AREA::MENUTAB)
		return { TAB_LEFT + t.iIndex * TAB_STEP,
				 TAB_TOP,
				 TAB_SIZE,
				 TAB_SIZE };

	return float4_t();
}

shared_ptr<ITEM>& CInven::Get_SlotItem(const SLOT_POS& t)
{
	if (t.eArea == INVEN_AREA::EQUIP)
		return m_pEquipSlots[t.iIndex];
	else if (t.eArea == INVEN_AREA::BAG)
		return m_vecBackPack[t.iIndex];
	else if (t.eArea == INVEN_AREA::QUICK)
		return m_pQuickSlots[t.iIndex];
	else if (t.eArea == INVEN_AREA::LOOT && t.iIndex < m_pLootItems.lock()->size())
		return (*m_pLootItems.lock())[t.iIndex];

	static shared_ptr<ITEM> pEmpty;
	pEmpty.reset();
	return pEmpty;
}

void CInven::Build_Instances()
{
	// 인스턴스 초기화
	m_Instances.clear();
	
	// 폰트 벡터 클리어
	m_ItemNumFontDesc.clear();
	m_ItemNameFontDesc.clear();

	Build_MenuTabInstances();
	switch (m_eCurrentMenu)
	{
	case Client::CInven::MENUTAB::INVEN:
		Build_InventoryInstances();
		break;
	case Client::CInven::MENUTAB::QUEST:
		Build_QuestInstances();
		break;
	case Client::CInven::MENUTAB::MAP:
		Build_MiniMapInstances();
		break;
	default:
		break;
	}
}

void CInven::Build_MenuTabInstances()
{
	// 선택된 아이콘 배경(원)
	Push_Rect(TAB_LEFT + TAB_STEP * ETOUI(m_eCurrentMenu), TAB_TOP, TAB_SIZE, TAB_SIZE, COLOR_TAB_SELECTED, TAB_SIZE * 0.5f);

	// 아이콘
	for (uint32_t i = 0; i < 3; i++)
		Push_MenuTabIcon(TAB_LEFT + TAB_STEP * i, TAB_TOP, TAB_SIZE, TAB_SIZE, i, 1);
	// 밑줄
	Push_Rect(TAB_LINE_LEFT, TAB_LINE_TOP, TAB_LINE_WIDTH, TAB_LINE_HEIGHT, COLOR_TAB_LINE, TAB_LINE_HEIGHT * 0.5f);
}

void CInven::Build_InventoryInstances()
{
	// 은행 돈
	// 아이콘


	// 현금
	m_iCash = { 0 };
	for (const auto& pBagSlot : m_vecBackPack)
	{
		if (nullptr == pBagSlot)
			continue;
		if (pBagSlot->iTypeID == ETOI(ITEM_ID::CASH))
			m_iCash += pBagSlot->iCount;
	}
	// 패널
	auto vSize = CGameInstance::Get().Measure_Font(TEXT("Font_30"), to_wstring(m_iCash).c_str());
	Push_Rect(CASH_RIGHT - (CASH_BASE_WIDTH + vSize.x), MONEY_TOP,
		vSize.x + CASH_BASE_WIDTH, MONEY_HEIGHT, COLOR_MONEY_BG, MONEY_RADIUS);

	// 아이콘
	Push_MoneyIcon(CASH_RIGHT - (CASH_BASE_WIDTH + vSize.x) + MONEY_ICON_OFFSET_X, MONEY_TOP,
		MONEY_ICON_SIZE, MONEY_HEIGHT, 1, 1);


	// 패널 그리기
	Push_Rect(PANEL_LEFT, PANEL_TOP, PANEL_WIDTH, PANEL_HEIGHT, COLOR_PANEL, RADIUS);
	// 블러 셰이더는 픽셀 좌표(좌상단 원점)로 판정하므로 다시 변환해서 넘김
	CGameInstance::Get().AddBlurField(PANEL_LEFT + g_iWinSizeX * 0.5f, g_iWinSizeY * 0.5f - PANEL_TOP, PANEL_WIDTH, PANEL_HEIGHT);

	// 장비칸 제목 패널 그리기
	Push_Rect(EQUIP_TITLE_LEFT, EQUIP_TITLE_TOP, EQUIP_TITLE_WIDTH, EQUIP_TITLE_HEIGHT, COLOR_TITLEBAR, RADIUS);

	// 장비칸 그리기
	for (int32_t i = 0; i < ETOI(EQUIP_SLOT::END); ++i)
		Push_Slot({ INVEN_AREA::EQUIP, i });

	// 가방칸 제목 패널 그리기
	Push_Rect(BAG_HEADER_LEFT, BAG_HEADER_TOP, BAG_HEADER_WIDTH, BAG_HEADER_HEIGHT, COLOR_TITLEBAR, RADIUS);

	// 가방칸 그리기
	for (int32_t i = 0; i < (int32_t)m_vecBackPack.size(); ++i)
		Push_Slot({ INVEN_AREA::BAG, i });

	// 퀵슬롯 패널 그리기
	Push_Rect(QUICK_PANEL_LEFT, QUICK_PANEL_TOP, QUICK_PANEL_WIDTH, QUICK_PANEL_HEIGHT, COLOR_PANEL, RADIUS);
	CGameInstance::Get().AddBlurField(QUICK_PANEL_LEFT + g_iWinSizeX * 0.5f, g_iWinSizeY * 0.5f - QUICK_PANEL_TOP, QUICK_PANEL_WIDTH, QUICK_PANEL_HEIGHT);

	// 퀵슬롯 그리기
	for (int32_t i = 0; i < 6; ++i)
		Push_Slot({ INVEN_AREA::QUICK, i });

	// 퀵슬롯 번호칸 그리기
	const f32_t    fStartX = -205.f;
	for (int32_t i = 0; i < 6; ++i)
		Push_Rect(fStartX + i * QUICK_STEP, -360.f, 17.5f, 17.5f, float4_t{ 1.f,1.f,1.f,1.f }, 3.75f);

	// 루팅
	auto pLootItems = m_pLootItems.lock();
	if (m_bLootOpen && nullptr != pLootItems && pLootItems->size() > 0)
	{
		// 루팅 패널 그리기
		Push_Rect(LOOT_PANEL_LEFT, LOOT_PANEL_TOP, LOOT_PANEL_WIDTH, 76.25f + LOOT_STEP * ((ETOI(pLootItems->size()) - 1) / 5 + 1), COLOR_PANEL, RADIUS);
		CGameInstance::Get().AddBlurField(LOOT_PANEL_LEFT + g_iWinSizeX * 0.5f, g_iWinSizeY * 0.5f - LOOT_PANEL_TOP, LOOT_PANEL_WIDTH, 76.25f + LOOT_STEP * ((ETOI(pLootItems->size()) - 1) / 5 + 1));

		// 루팅 제목 패널 그리기
		Push_Rect(LOOT_HEADER_LEFT, LOOT_HEADER_TOP, LOOT_HEADER_WIDTH, LOOT_HEADER_HEIGHT, COLOR_TITLEBAR, RADIUS);

		// 루팅 슬롯 그리기
		for (int32_t i = 0; i < ((ETOI(pLootItems->size()) - 1) / 5 + 1) * 5; ++i)
		{
			Push_Slot({ INVEN_AREA::LOOT, i });
		}
	}

	// 선택된 칸 주황 테두리 강조
	if (Is_Slot(m_tSelectedSlot))
	{
		float4_t r = Get_SlotRect(m_tSelectedSlot);
		Push_Rect(r.x, r.y, r.z, r.w, COLOR_SELECTED, RADIUS, BORDER_SELECTED);
	}

	// 마우스 호버 칸 강조
	if (Is_Slot(m_tHoveredSlot))
	{
		float4_t r = Get_SlotRect(m_tHoveredSlot);
		Push_Rect(r.x, r.y, r.z, r.w, COLOR_HOVER, RADIUS);
	}

	// 드래그 중인경우
	// 1. 마우스에 아이콘을 그린다.
	// 2. 드래그중인 아이템이 장비칸에 장착 가능한 아이템이라면 
	//    장착 가능한 부위를 확인 후 장비칸에 초록색 테두리로 표현
	if (m_eDragState == DRAG_STATE::DRAGGING)
	{
		// 마우스가 잡고 있는 아이템 아이콘
		float4_t rFromSlot = Get_SlotRect(m_tDraggedItemSlot);
		float4_t rDraggedIcon = { m_ptMouse.x - rFromSlot.z * 0.5f,
								  m_ptMouse.y + rFromSlot.w * 0.5f,		// y 위쪽이라 위 변 = 커서 + 높이/2
								  rFromSlot.z, rFromSlot.w };
		Push_ItemIcon(rDraggedIcon, Get_SlotItem(m_tDraggedItemSlot), ALPHA_DRAGGED);

		// 이 아이템이 들어갈 수 있는 장비 칸을 초록 테두리로 표현
		const shared_ptr<ITEM>& pDraggedItem = Get_SlotItem(m_tDraggedItemSlot);
		for (int32_t i = 0; i < ETOI(EQUIP_SLOT::END); ++i)
		{
			SLOT_POS tDstEquipSlot = { INVEN_AREA::EQUIP, i };
			if (tDstEquipSlot == m_tDraggedItemSlot || false == CanPlace(pDraggedItem, tDstEquipSlot))
				continue;

			float4_t r = Get_SlotRect(tDstEquipSlot);
			Push_Rect(r.x, r.y, r.z, r.w, COLOR_PLACEABLE_GLOW, RADIUS);
			Push_Rect(r.x, r.y, r.z, r.w, COLOR_PLACEABLE_LINE, RADIUS, BORDER_PLACEABLE);
		}
	}
}

void CInven::Build_MiniMapInstances()
{
	CGameInstance::Get().AddBlurField(0, 0, g_iWinSizeX, g_iWinSizeY);
	
	int32_t iLevel = (int32_t)CGameInstance::Get().Get_CurrentLevelIndex();
	int32_t iSlice = iLevel - ETOI(LEVEL::BASE);
	if (iSlice < 0 || iSlice > 3)
		return;

	Push_MiniMap(MINIMAP_LEFT, MINIMAP_TOP, MINIMAP_SIZE, MINIMAP_SIZE, iSlice, 1.f);

	// 2. 플레이어 월드 좌표 → UV
	auto pPlayer = CGameInstance::Get().Find_GameObject(ETOUI(LEVEL::STATIC), TEXT("Layer_Static"), GO::Player);
	if (nullptr == pPlayer)
		return;
	float3_t vPos;
	XMStoreFloat3(&vPos, pPlayer->Get_Transform()->Get_State(STATE::POSITION));

	// px = ux*x + uz*z + uc,   py = vx*x + vz*z + vc   (2048 픽셀 기준)
	// u = px / 2048,  v = py / 2048
	static const f32_t MINIMAP_XFORM[4][6] = {
		//  ux       uz       uc          vx       vz        vc
		{ 19.6702f, 11.3280f, 2045.0369f, 11.3280f, -19.6702f, -195.8963f }, // 0 BASE
		{  3.1691f,  1.8250f, 1396.6824f,  1.8250f,  -3.1691f,  759.7086f }, // 1 ZEROZONE
		{  3.5495f,  2.0441f, 1148.4207f,  2.0441f,  -3.5495f, 1062.8835f }, // 2 LAB_1
		{  3.5495f,  2.0441f, -370.4513f,  2.0441f,  -3.5495f,  233.9225f }, // 3 LAB_2
	};
	const f32_t* m = MINIMAP_XFORM[iSlice];
	f32_t u = (m[0] * vPos.x + m[1] * vPos.z + m[2]) / 2048.f;
	f32_t v = (m[3] * vPos.x + m[4] * vPos.z + m[5]) / 2048.f;

	f32_t fX = MINIMAP_LEFT + u * MINIMAP_SIZE;
	f32_t fY = MINIMAP_TOP - v * MINIMAP_SIZE;

	// 4. 마커: 아이콘 원의 중심(위에서 1/3)이 (fX, fY)에 오도록
	Push_MiniMapPlayerIcon(fX - MINIMAP_PLAYER_W * 0.5f,
		fY + MINIMAP_PLAYER_H / 3.f,
		MINIMAP_PLAYER_W, MINIMAP_PLAYER_H, 0, 1.f);
}

void CInven::Build_QuestInstances()
{
}

HRESULT CInven::Ready_Components()
{
	if (FAILED(__super::Add_Component(ETOUI(LEVEL::STATIC), Proto::VS_UI,
		TEXT("Com_VS"), m_pVSCom)))
		return E_FAIL;

	if (FAILED(__super::Add_Component(ETOUI(LEVEL::STATIC), Proto::PS_UI,
		TEXT("Com_PS"), m_pPSCom)))
		return E_FAIL; 

	if (FAILED(__super::Add_Component(ETOUI(LEVEL::STATIC), Proto::Texture_ItemIcons,
			TEXT("Com_ItemIconTex"), m_pIconTexCom)))
		return E_FAIL;	

	if (FAILED(__super::Add_Component(ETOUI(LEVEL::STATIC), Proto::Texture_EquipIcon,
			TEXT("Com_EquipIconTex"), m_pEquipIconTexCom)))
		return E_FAIL;	

	if (FAILED(__super::Add_Component(ETOUI(LEVEL::STATIC), Proto::Texture_MoneyIcon,
			TEXT("Com_MoneyIconTex"), m_pMoneyIconTexCom)))
		return E_FAIL;	

	if (FAILED(__super::Add_Component(ETOUI(LEVEL::STATIC), Proto::Texture_MenuTabIcon,
			TEXT("Com_MenuTabIconTex"), m_pMenuTabIconTexCom)))
		return E_FAIL;	

	if (FAILED(__super::Add_Component(ETOUI(LEVEL::STATIC), Proto::Texture_MiniMapIcon,
			TEXT("Com_MiniMapIconTex"), m_pMiniMapIconTexCom)))
		return E_FAIL;	

	if (FAILED(__super::Add_Component(ETOUI(LEVEL::STATIC), Proto::Texture_MiniMapPlayerIcon,
			TEXT("Com_MiniMapPlayerIconTex"), m_pMiniMapPlayerIconTexCom)))
		return E_FAIL;	

	return S_OK;
}

HRESULT CInven::Ready_InstanceBuffer()
{
	D3D11_BUFFER_DESC desc{};
	desc.ByteWidth = sizeof(VTXUI_INSTANCE) * m_iMaxInstance;
	desc.Usage = D3D11_USAGE_DYNAMIC;
	desc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
	desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
	if (FAILED(m_pDevice->CreateBuffer(&desc, nullptr, &m_pInstanceVB)))
		return E_FAIL;
	m_Instances.reserve(m_iMaxInstance);
	return S_OK;
}

void CInven::Push_Rect(f32_t fLeft, f32_t fTop, f32_t fWidth, f32_t fHeight, float4_t vColor, f32_t fRadius, f32_t fBorder)
{
	// 좌상단과 우하단을 각각 정수 픽셀로 반올림 (1px 테두리가 픽셀 사이에 끼지 않게)
	f32_t fSnapLeft = floorf(fLeft + 0.5f);
	f32_t fSnapTop = floorf(fTop + 0.5f);
	f32_t fSnapRight = floorf(fLeft + fWidth + 0.5f);
	f32_t fSnapBottom = floorf(fTop - fHeight + 0.5f);	// 직교 공간은 y 위쪽 -> 아래 변 = 위 변 - 높이

	m_Instances.push_back({ { fSnapLeft, fSnapTop, fSnapRight - fSnapLeft, fSnapTop - fSnapBottom },
							vColor, { fRadius, fBorder, 0.f, 0.f }, { 0.f, 0.f, 1.f, 1.f } });
}

void CInven::Push_Bar(f32_t fLeft, f32_t fTop, f32_t fWidth, f32_t fHeight, f32_t fRatio, float4_t vBgColor, float4_t vFillColor, f32_t fRadius)
{
	fRatio = max(0.f, min(1.f, fRatio));
	Push_Rect(fLeft, fTop, fWidth, fHeight, vBgColor, fRadius);
	if (fRatio > 0.f)
		Push_Rect(fLeft, fTop, fWidth * fRatio, fHeight, vFillColor, fRadius);
}
void CInven::Push_Icon(f32_t fLeft, f32_t fTop, f32_t fWidth, f32_t fHeight, int32_t iIconIndex, f32_t fAlpha)
{
	f32_t fSnapLeft = floorf(fLeft + 0.5f);
	f32_t fSnapTop = floorf(fTop + 0.5f);
	f32_t fSnapRight = floorf(fLeft + fWidth + 0.5f);
	f32_t fSnapBottom = floorf(fTop - fHeight + 0.5f);	// 직교 공간은 y 위쪽 -> 아래 변 = 위 변 - 높이

	m_Instances.push_back({ { fSnapLeft, fSnapTop, fSnapRight - fSnapLeft, fSnapTop - fSnapBottom },
							{ 1.f, 1.f, 1.f, fAlpha }, { 0.f, 0.f, 1.f, (f32_t)iIconIndex }, { 0.f, 0.f, 1.f, 1.f } });
}
void CInven::Push_EquipIcon(f32_t fLeft, f32_t fTop, f32_t fWidth, f32_t fHeight, int32_t iIconIndex, f32_t fAlpha)
{
	f32_t fSnapLeft = floorf(fLeft + 0.5f);
	f32_t fSnapTop = floorf(fTop + 0.5f);
	f32_t fSnapRight = floorf(fLeft + fWidth + 0.5f);
	f32_t fSnapBottom = floorf(fTop - fHeight + 0.5f);

	m_Instances.push_back({ { fSnapLeft, fSnapTop, fSnapRight - fSnapLeft, fSnapTop - fSnapBottom },
							{ 1.f, 1.f, 1.f, fAlpha }, { 0.f, 0.f, 3.f, (f32_t)iIconIndex }, { 0.f, 0.f, 1.f, 1.f } });
}

void CInven::Push_MoneyIcon(f32_t fLeft, f32_t fTop, f32_t fWidth, f32_t fHeight, int32_t iIconIndex, f32_t fAlpha)
{
	f32_t fSnapLeft = floorf(fLeft + 0.5f);
	f32_t fSnapTop = floorf(fTop + 0.5f);
	f32_t fSnapRight = floorf(fLeft + fWidth + 0.5f);
	f32_t fSnapBottom = floorf(fTop - fHeight + 0.5f);	

	m_Instances.push_back({ { fSnapLeft, fSnapTop, fSnapRight - fSnapLeft, fSnapTop - fSnapBottom },
							{ 1.f, 1.f, 1.f, fAlpha }, { 0.f, 0.f, 4.f, (f32_t)iIconIndex }, { 0.f, 0.f, 1.f, 1.f } });
}
void CInven::Push_MenuTabIcon(f32_t fLeft, f32_t fTop, f32_t fWidth, f32_t fHeight, int32_t iIconIndex, f32_t fAlpha)
{
	f32_t fSnapLeft = floorf(fLeft + 0.5f);
	f32_t fSnapTop = floorf(fTop + 0.5f);
	f32_t fSnapRight = floorf(fLeft + fWidth + 0.5f);
	f32_t fSnapBottom = floorf(fTop - fHeight + 0.5f);

	m_Instances.push_back({ { fSnapLeft, fSnapTop, fSnapRight - fSnapLeft, fSnapTop - fSnapBottom },
							{ 1.f, 1.f, 1.f, fAlpha }, { 0.f, 0.f, 5.f, (f32_t)iIconIndex }, { 0.f, 0.f, 1.f, 1.f } });
}
void CInven::Push_MiniMap(f32_t fLeft, f32_t fTop, f32_t fWidth, f32_t fHeight, int32_t iIconIndex, f32_t fAlpha)
{
	f32_t fSnapLeft = floorf(fLeft + 0.5f);
	f32_t fSnapTop = floorf(fTop + 0.5f);
	f32_t fSnapRight = floorf(fLeft + fWidth + 0.5f);
	f32_t fSnapBottom = floorf(fTop - fHeight + 0.5f);

	m_Instances.push_back({ { fSnapLeft, fSnapTop, fSnapRight - fSnapLeft, fSnapTop - fSnapBottom },
							{ 1.f, 1.f, 1.f, fAlpha }, { 0.f, 0.f, 6.f, (f32_t)iIconIndex }, { 0.f, 0.f, 1.f, 1.f } });
}
void CInven::Push_MiniMapPlayerIcon(f32_t fLeft, f32_t fTop, f32_t fWidth, f32_t fHeight, int32_t iIconIndex, f32_t fAlpha)
{
	f32_t fSnapLeft = floorf(fLeft + 0.5f);
	f32_t fSnapTop = floorf(fTop + 0.5f);
	f32_t fSnapRight = floorf(fLeft + fWidth + 0.5f);
	f32_t fSnapBottom = floorf(fTop - fHeight + 0.5f);

	m_Instances.push_back({ { fSnapLeft, fSnapTop, fSnapRight - fSnapLeft, fSnapTop - fSnapBottom },
							{ 1.f, 1.f, 1.f, fAlpha }, { 0.f, 0.f, 7.f, (f32_t)iIconIndex }, { 0.f, 0.f, 1.f, 1.f } });
}
void CInven::Push_Slot(const SLOT_POS& t)
{
	// 매개변수 t를 통째로 그리는 함수

	// 칸 그리기
	float4_t r = Get_SlotRect(t);
	Push_Rect(r.x, r.y, r.z, r.w, COLOR_SLOT_BG, RADIUS);			// 어두운 배경
	Push_Rect(r.x, r.y, r.z, r.w, COLOR_SLOT_FRAME, RADIUS, BORDER_FRAME);	// 밝은 흰색 테두리

	// 아이템 아이콘 그리기
	// 드래그를 한 상태이고 현재 위치가 드래그를 시작한 위치라면 알파값을 0.3으로 설정하여 살짝 투명하게 그림
	// 드래그를 한 상태가 아니라면 현재 위치에 있는 아이템을 알파값 1로 설정하여 그린다.
	auto pItem = Get_SlotItem(t);
	if (pItem != nullptr)
	{
		bool_t bDragSource = (m_eDragState == DRAG_STATE::DRAGGING && t == m_tDraggedItemSlot);
		Push_ItemIcon(r, pItem, bDragSource ? ALPHA_DRAG_SOURCE : 1.f);
	}
	else if(t.eArea == INVEN_AREA::EQUIP)
	{
		Push_EquipIcon(r.x + EQUIP_EMPTY_ICON_OFFSET_X, r.y - EQUIP_EMPTY_ICON_OFFSET_Y,
			EQUIP_EMPTY_ICON_SIZE, EQUIP_EMPTY_ICON_SIZE, t.iIndex, ALPHA_EQUIP_EMPTY_ICON);
	}
	// 아이템 이름 그리기
	if (pItem)
	{
		float2_t fFontSize = CGameInstance::Get().Measure_Font(TEXT("Font_8"), pItem->strItemName.c_str());
		f32_t fRightMargin = 2.5f;
		f32_t fBarW = fFontSize.x + 0.625f;
		f32_t fBarH = fFontSize.y + 0.625f;
		f32_t fBarL = r.x + r.z - fBarW - fRightMargin;
		f32_t fBarT = r.y - r.w + ITEM_NAME_HEIGHT;
		Push_Rect(fBarL, fBarT, fBarW, fBarH, COLOR_DURABILITY_BG, fBarH * 0.5f);

		ITEMNAMEFONTS_DESC Desc = {};
		Desc.FontPos = float4_t(fBarL + g_iWinSizeX * 0.5f, g_iWinSizeY * 0.5f - fBarT + 2.5f, 0.f, 1.f);
		Desc.strNameItem = pItem->strItemName.c_str();
		m_ItemNameFontDesc.push_back(Desc);
	}

	// 내구도 바 그리기
	if (pItem && pItem->fMaxDurability > 0.f)
	{
		f32_t fBarW = r.z / 3.f;
		f32_t fBarH = r.w * 0.09f;
		f32_t fRightMargin = 2.5f;
		f32_t fBarL = r.x + r.z - fBarW - fRightMargin;
		f32_t fBarT = r.y - r.w + ITEM_NAME_HEIGHT + fBarH;
		Push_Bar(fBarL, fBarT, fBarW, fBarH,
			pItem->fDurability / pItem->fMaxDurability,
			COLOR_DURABILITY_BG, COLOR_DURABILITY_FILL, fBarH * 0.5f);
	}
	// 아이템 개수 그리기
	else if (pItem && pItem->iMaxStack > 1)
	{
		auto iNumItem = pItem->iCount;
		float2_t fFontSize = CGameInstance::Get().Measure_Font(TEXT("Font_8"), to_wstring(iNumItem).c_str());
		f32_t fRightMargin = 2.5f;
		f32_t fBarW = fFontSize.x + 2.5f;
		f32_t fBarH = fFontSize.y + 0.625f;
		f32_t fBarL = r.x + r.z - fBarW - fRightMargin;
		f32_t fBarT = r.y - r.w + ITEM_NAME_HEIGHT + fBarH;
		Push_Rect(fBarL, fBarT, fBarW, fBarH, COLOR_DURABILITY_BG, fBarH * 0.5f);

		ITEMNUMFONTS_DESC Desc = {};
		Desc.FontPos = float4_t(fBarL + g_iWinSizeX * 0.5f, g_iWinSizeY * 0.5f - fBarT + 2.5f, 0.f, 1.f);
		Desc.iNumItem = iNumItem;
		m_ItemNumFontDesc.push_back(Desc);
	}
}

HRESULT CInven::Render_InvenFont()
{
	// 현금
	auto vSize = CGameInstance::Get().Measure_Font(TEXT("Font_30"), to_wstring(m_iCash).c_str());
	float x = CASH_RIGHT - vSize.x;
	float y = MONEY_TOP;
	CGameInstance::Get().Draw_Font(TEXT("Font_30"), to_wstring(m_iCash).c_str(), XMVectorSet(g_iWinSizeX * 0.5f + x - 5.f, g_iWinSizeY * 0.5f - y + 5.f, 0.f, 0.f), XMVectorSet(1.f, 1.f, 1.f, 1.f));

	// 장비
	CGameInstance::Get().Draw_Font(TEXT("Font_12"), TEXT("장비"), XMVectorSet(TEXT_EQUIP_TITLE_X, TEXT_EQUIP_TITLE_Y, 0.f, 0.f), XMVectorSet(1.f, 1.f, 1.f, 1.f));

	// 가방( 20 / 73 )
	CGameInstance::Get().Draw_Font(TEXT("Font_18"), TEXT("가방"), XMVectorSet(TEXT_BAG_HEADER_X, TEXT_BAG_HEADER_Y, 0.f, 0.f), XMVectorSet(1.f, 1.f, 1.f, 1.f));

	// 퀵슬롯 설명 
	auto QuickSize = CGameInstance::Get().Measure_Font(TEXT("Font_12"), TEXT("아이템을 슬롯으로 드래그하여 퀵슬롯을 설정하세요"));
	CGameInstance::Get().Draw_Font(TEXT("Font_12"), TEXT("아이템을 슬롯으로 드래그하여 퀵슬롯을 설정하세요"), XMVectorSet((g_iWinSizeX - QuickSize.x) * 0.5f, 722.5f, 0.f, 0.f), XMVectorSet(1.f, 1.f, 1.f, 1.f));

	// 퀵슬롯 번호
	f32_t    fStartX = 597.5f;
	for (int32_t i = 0; i < 6; ++i)
		CGameInstance::Get().Draw_Font(TEXT("Font_12"), to_wstring(i + 3).c_str(), XMVectorSet(fStartX + QUICK_STEP * i, 812.5f, 0.f, 0.f), XMVectorSet(0.f, 0.f, 0.f, 1.f));

	// 슬롯 폰트(아이템 이름)
	for (const auto& Font_Desc : m_ItemNameFontDesc)
		CGameInstance::Get().Draw_Font(TEXT("Font_8"), Font_Desc.strNameItem.c_str(), XMLoadFloat4(&Font_Desc.FontPos), XMVectorSet(1.f, 1.f, 1.f, 1.f));

	// 슬롯 폰트(아이템 개수)
	for (const auto& Font_Desc : m_ItemNumFontDesc)
		CGameInstance::Get().Draw_Font(TEXT("Font_8"), to_wstring(Font_Desc.iNumItem).c_str(), XMLoadFloat4(&Font_Desc.FontPos), XMVectorSet(1.f, 1.f, 1.f, 1.f));

	const tchar_t* szLabel[10] = { TEXT("총기"),TEXT("총기"),TEXT("근접 무기"),TEXT("머리"),TEXT("신체"),TEXT("얼굴") ,TEXT("헤드폰") ,TEXT("가방") ,TEXT("토템"), TEXT("토템") };
	f32_t fStartY = 250.f;
	// 장비창 폰트(라벨)
	for (uint32_t i = 0; i < 10; ++i)
	{
		auto fSize = CGameInstance::Get().Measure_Font(TEXT("Font_12"), szLabel[i]);

		CGameInstance::Get().Draw_Font(TEXT("Font_12"), szLabel[i], XMVectorSet(g_iWinSizeX * 0.5f + EQUIP_LEFT + EQUIP_WIDTH * 0.5f + EQUIP_STEP_X * (i % 5) - fSize.x * 0.5f,
			fStartY + EQUIP_STEP_Y * (i / 5), 0.f, 1.f), XMVectorSet(1.f, 1.f, 1.f, 1.f));
	}

	auto pLootItems = m_pLootItems.lock();
	if (nullptr != pLootItems)
	{
		// 루팅 큰 제목
		CGameInstance::Get().Draw_Font(TEXT("Font_30"), m_strLootTag.c_str(), XMVectorSet(TEXT_LOOT_TITLE_X, TEXT_LOOT_TITLE_Y, 0.f, 0.f), XMVectorSet(1.f, 1.f, 1.f, 1.f));

		// 루팅 개수
		auto LootTitleSize = CGameInstance::Get().Measure_Font(TEXT("Font_30"), m_strLootTag.c_str());
		auto iNumLootItems = pLootItems->size();
		wstring str = L"(" + to_wstring(iNumLootItems) + L"/" + to_wstring(((ETOI(iNumLootItems) - 1) / 5 + 1) * 5) + L")";
		CGameInstance::Get().Draw_Font(TEXT("Font_12"), str.c_str(), XMVectorSet(TEXT_LOOT_TITLE_X + LootTitleSize.x, TEXT_LOOT_TITLE_Y + LootTitleSize.y * 0.5f - 7.5f, 0.f, 0.f), XMVectorSet(1.f, 1.f, 1.f, 1.f));

		// 루팅 헤더
		CGameInstance::Get().Draw_Font(TEXT("Font_12"), m_strLootTag.c_str(), XMVectorSet(TEXT_LOOT_HEADER_X, TEXT_LOOT_HEADER_Y, 0.f, 0.f), XMVectorSet(1.f, 1.f, 1.f, 1.f));

		// 루팅 개수
		LootTitleSize = CGameInstance::Get().Measure_Font(TEXT("Font_12"), m_strLootTag.c_str());
		str = L"(" + to_wstring(iNumLootItems) + L"/" + to_wstring(((ETOI(iNumLootItems) - 1) / 5 + 1) * 5) + L")";
		CGameInstance::Get().Draw_Font(TEXT("Font_12"), str.c_str(), XMVectorSet(TEXT_LOOT_HEADER_X + LootTitleSize.x, TEXT_LOOT_HEADER_Y, 0.f, 0.f), XMVectorSet(1.f, 1.f, 1.f, 1.f));
	}
	return S_OK;
}


void CInven::Find_Collided_TabBarSlot(POINT pt)
{
	for (int32_t i = 0; i < 3; ++i)
	{
		if (Is_InRect(pt, Get_SlotRect({ INVEN_AREA::MENUTAB, i }))
			&& CGameInstance::Get().Mouse_Down(DIM::LB))
			m_eCurrentMenu = CInven::MENUTAB(i);
	}
}

CInven::SLOT_POS CInven::Find_Collided_InventorySlot(POINT pt)
{
	for (int32_t i = 0; i < ETOI(EQUIP_SLOT::END); ++i)
	{
		if (Is_InRect(pt, Get_SlotRect({ INVEN_AREA::EQUIP, i })))
			return { INVEN_AREA::EQUIP, i };
	}
	for (int32_t i = 0; i < (int32_t)m_vecBackPack.size(); ++i)
	{
		if (Is_InRect(pt, Get_SlotRect({ INVEN_AREA::BAG, i })))
			return { INVEN_AREA::BAG, i };
	}
	for (int32_t i = ETOI(QUICK_SLOT::QUICK_3); i < ETOI(QUICK_SLOT::END); ++i)
	{
		if (Is_InRect(pt, Get_SlotRect({ INVEN_AREA::QUICK, i })))
			return { INVEN_AREA::QUICK, i };
	}
	auto pLootItems = m_pLootItems.lock();
	if (nullptr != pLootItems)
	{
		for (int32_t i = 0; i < ETOI(pLootItems->size()); ++i)
		{
			if (Is_InRect(pt, Get_SlotRect({ INVEN_AREA::LOOT, i })))
				return { INVEN_AREA::LOOT, i };
		}
	}
	if (Is_InRect(pt, { PANEL_LEFT, PANEL_TOP, PANEL_WIDTH, PANEL_HEIGHT }))
	{
		return { INVEN_AREA::END, -1 };
	}
	return { INVEN_AREA::OUTSIDE, -1 };
}

bool_t CInven::Is_InRect(POINT pt, const float4_t& vRect)
{
	return pt.x >= vRect.x && pt.x < vRect.x + vRect.z
		&& pt.y <= vRect.y && pt.y > vRect.y - vRect.w;	// y 위쪽 : 위 변(vRect.y) 이하, 아래 변 초과
}

bool_t CInven::Is_Slot(const SLOT_POS& t)
{
	return t.eArea == INVEN_AREA::EQUIP || t.eArea == INVEN_AREA::BAG || t.eArea == INVEN_AREA::QUICK || t.eArea == INVEN_AREA::LOOT;
}

void CInven::Update_DragState()
{
	bool_t bPressed = CGameInstance::Get().Mouse_Down(DIM::LB);    // 눌린 순간
	bool_t bReleased = CGameInstance::Get().Mouse_Up(DIM::LB);     // 뗀 순간

	switch (m_eDragState)
	{
	case DRAG_STATE::IDLE:
		if (false == bPressed)
			break;
		// 장비 or 가방칸을 눌렀는지 확인 + 아이템이 있는 칸인지 확인
		if (Is_Slot(m_tHoveredSlot) && nullptr != Get_SlotItem(m_tHoveredSlot))
		{
			// 아이템 있는 칸을 누름 -> 아직 클릭인지 드래그인지 모름
			m_eDragState = DRAG_STATE::PRESSED;
			m_tDraggedItemSlot = m_tHoveredSlot;
			m_ptPress = m_ptMouse;
		}
		else
		{
			m_tSelectedSlot = {};
		}
		break;

	case DRAG_STATE::PRESSED:
		if (bReleased)
		{
			// 안 움직이고 뗌 = 클릭 -> m_tDraggedItemSlot을 선택했다고 판정 + 누르기 종료
			m_tSelectedSlot = m_tDraggedItemSlot;
			m_tDraggedItemSlot = {};
			m_eDragState = DRAG_STATE::IDLE;
		}
		else if (labs(m_ptMouse.x - m_ptPress.x) + labs(m_ptMouse.y - m_ptPress.y) > 5)
		{
			// 누른 채로 4픽셀 넘게 움직임 = 드래그 시작
			m_eDragState = DRAG_STATE::DRAGGING;
		}
		break;

	case DRAG_STATE::DRAGGING:
		if (bReleased)
		{
			// 마우스 아래 칸에 놓기
			Drop(m_tDraggedItemSlot, m_tHoveredSlot);
			m_eDragState = DRAG_STATE::IDLE;
		}
		break;
	}
}

void CInven::Drop(const SLOT_POS& tSrcSlot, const SLOT_POS& tDstSlot)
{
	// 0. 마우스로 잡은 슬롯에 아이템이 없다면(nullptr) return
	shared_ptr<ITEM>& rSrcItem = Get_SlotItem(tSrcSlot);
	if (nullptr == rSrcItem)
		return;

	// 1. 패널 밖 -> 버리기
	if (tDstSlot.eArea == INVEN_AREA::OUTSIDE)
	{
		// 나중에 월드에 아이템 오브젝트를 떨어뜨리기
		rSrcItem = nullptr;
		// 선택한 슬롯의 아이템을 떨어트릴 수 있으니 m_tSelectedSlot 초기화하여 주황색 표시 없애기
		if (m_tSelectedSlot == tSrcSlot)
			m_tSelectedSlot = {};
		return;
	}

	// 2. 칸이 아닌 곳(칸 사이 틈) 또는 같은 칸 -> 원위치
	if (false == Is_Slot(tDstSlot) || tDstSlot == tSrcSlot)
		return;


	// 3. 집은 아이템이 놓은 칸에 못 들어감 -> 원위치
	if (false == CanPlace(rSrcItem, tDstSlot))
		return;

	// 4. 같은 아이템 + 겹치기 가능 -> 합치기
	shared_ptr<ITEM>& rDstItem = Get_SlotItem(tDstSlot);
	// 목적지 슬롯에 아이템이 있다 && 목적지 아이템이 겹칠 수 있다 && 목적지 아이템과 소스 아이템의 아이템 타입이 같다.
	if (nullptr != rDstItem && rDstItem->bStackable && rDstItem->iTypeID == rSrcItem->iTypeID)
	{
		int32_t iSpace = rDstItem->iMaxStack - rDstItem->iCount;        // 놓을 칸에 남은 자리
		int32_t iItemCnt = min(rSrcItem->iCount, iSpace);				// 실제로 옮길 개수

		if (iItemCnt > 0)
		{
			rDstItem->iCount += iItemCnt;
			rSrcItem->iCount -= iItemCnt;
			if (rSrcItem->iCount <= 0)									// Src의 개수를 다 옮겼으면 Src 칸 비우기
				rSrcItem = nullptr;
			return;
		}
		// 놓은 칸이 이미 꽉 차 있어서 못옮긴다면 (iItemCnt == 0) 
		// 아래로 내려가서 교환 swap(rSrcItem, rDstItem);
	}

	// 5. 이동 또는 교환
	//    놓은 칸에 아이템이 있으면, 그게 집은 칸으로 갈 수 있어야 함을 확인
	if (false == CanPlace(rDstItem, tSrcSlot))
		return;
	swap(rSrcItem, rDstItem);

	// 선택 테두리가 아이템을 따라가게
	if (m_tSelectedSlot == tSrcSlot)
		m_tSelectedSlot = tDstSlot;
	else if (m_tSelectedSlot == tDstSlot)
		m_tSelectedSlot = tSrcSlot;
}

void CInven::Push_ItemIcon(const float4_t& vRect, const shared_ptr<ITEM>& pItem, f32_t fAlpha)
{
	if (nullptr == pItem)
		return;

	f32_t fIconSize = min(vRect.z, vRect.w) - 7.5f;
	f32_t fIconLeft = vRect.x + (vRect.z - fIconSize) * 0.5f;
	f32_t fIconTop = vRect.y - (vRect.w - fIconSize) * 0.5f;
	Push_Icon(fIconLeft, fIconTop, fIconSize, fIconSize, pItem->iTypeID, fAlpha);
}

bool_t CInven::CanPlace(const shared_ptr<ITEM>& pItem, const SLOT_POS& tDstSlot)
{
	// CanPlace -> pItem을 tDstSlot에 넣을 수 있는지를 확인하는 함수

	// 놓을 칸이 비어있다면 비어있는 칸의 pItem은 nullptr이 들어온다 -> CanPlace(nullptr, tSrcSlot)이 불린다.
	// Drop에서 빈 칸에 놓을 때, 놓은 칸의 "빈 것"이 집은 칸으로 가는지 검사하므로 필요
	// (예: 장착한 총을 빈 가방 칸으로 → 총 칸이 비게 됨 = 허용)
	if (nullptr == pItem)                      // 빈 슬롯은 어디든 놓을 수 있음
		return true;

	if (tDstSlot.eArea == INVEN_AREA::BAG || tDstSlot.eArea == INVEN_AREA::LOOT)     // 가방, 루팅 칸에는 뭐든 들어감
		return true;

	if (tDstSlot.eArea == INVEN_AREA::QUICK)   // 퀵슬롯에는 사용 아이템만 들어감
	{
		if (pItem->eItemType == ITEM_TYPE::FOOD || pItem->eItemType == ITEM_TYPE::MEDICAL)
			return true;
		else
			return false;
	}

	// 장비 칸의 규칙(장비칸에서의 iIndex -> 장비칸 슬롯 정보)
	switch (static_cast<EQUIP_SLOT>(tDstSlot.iIndex))  
	{
	case EQUIP_SLOT::GUN_1:
	case EQUIP_SLOT::GUN_2:
		return pItem->eItemType == ITEM_TYPE::GUN;

	case EQUIP_SLOT::MELEE:
		return pItem->eItemType == ITEM_TYPE::MELEE;

	case EQUIP_SLOT::HEAD:
		return pItem->eItemType == ITEM_TYPE::ARMOR
			&& static_pointer_cast<ARMOR>(pItem)->eSlot == ARMOR_SLOT::HEAD;

	case EQUIP_SLOT::BODY:
		return pItem->eItemType == ITEM_TYPE::ARMOR
			&& static_pointer_cast<ARMOR>(pItem)->eSlot == ARMOR_SLOT::BODY;

	case EQUIP_SLOT::FACE:
		return pItem->eItemType == ITEM_TYPE::FACEMASK;

	case EQUIP_SLOT::HEADSET:
		return pItem->eItemType == ITEM_TYPE::HEADSET;

	case EQUIP_SLOT::BACKPACK:
		return pItem->eItemType == ITEM_TYPE::BACKPACK;

	case EQUIP_SLOT::TOTEM_1:
	case EQUIP_SLOT::TOTEM_2:
		return pItem->eItemType == ITEM_TYPE::TOTEM;

	default:
		return false;
	}
}

shared_ptr<CInven> CInven::Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
{
	auto pInstance= shared_ptr<CInven>(new CInven(pDevice, pContext));
	if (FAILED(pInstance->Initialize_Prototype()))
	{
		MSG_BOX("Create Failed : Inven");
		pInstance.reset();
	}
	return pInstance;
}

shared_ptr<CPrototype> CInven::Clone(void* pArg)
{
	auto pInstance = shared_ptr<CInven>(new CInven(*this));
	if (FAILED(pInstance->Initialize(pArg)))
	{
		MSG_BOX("Clone Failed : Inven");
		pInstance.reset();
	}
	return pInstance;
}


