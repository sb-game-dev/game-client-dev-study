#pragma once
#include "Client_Defines.h"

namespace Client
{
	inline shared_ptr<ITEM> Make_Item(shared_ptr<ITEM> pItem, ITEM_TYPE eType, const wchar_t* pName,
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

	inline void Make_DeadBox_Scav(vector<shared_ptr<ITEM>>& Items, LEVEL eLevel = LEVEL::ZEROZONE)
	{
		Items.clear();

		switch (eLevel)
		{
		case Client::LEVEL::ZEROZONE:
			Items.push_back(Make_Item(make_shared<GUN>(), ITEM_TYPE::GUN, TEXT("PM"), ITEM_ID::PST_PM_NORMAL, 2, 1, 1, 100, 45));
			Items.back()->strModelPath = Proto::Model_Weapon_PM;

			if (rand() % 2 == 0) Items.push_back(Make_Item(make_shared<ITEM>(), ITEM_TYPE::MISC, L"콜드 코어 조각", ITEM_ID::COLDCORE, 1, 1, 99));
			if (rand() % 2 == 0) Items.push_back(Make_Item(make_shared<ITEM>(), ITEM_TYPE::MISC, L"깃털", ITEM_ID::FEATHER, 1, 1, 99));
			if (rand() % 2 == 0) Items.push_back(Make_Item(make_shared<ITEM>(), ITEM_TYPE::MISC, L"너트", ITEM_ID::NUT, 1, 1, 99));
			if (rand() % 2 == 0) Items.push_back(Make_Item(make_shared<ITEM>(), ITEM_TYPE::MISC, L"배터리", ITEM_ID::BATTERYR6, 1, 1, 99));
			if (rand() % 2 == 0) Items.push_back(Make_Item(make_shared<ITEM>(), ITEM_TYPE::MEDICAL, L"지혈 붕대", ITEM_ID::BANDAGE, 1, 2, 3));
			if (rand() % 2 == 0) Items.push_back(Make_Item(make_shared<ITEM>(), ITEM_TYPE::MISC, L"현금", ITEM_ID::CASH, 1, rand() % 200 + 100, INT_MAX));
			break;
		case Client::LEVEL::LAB_1:
			break;
		case Client::LEVEL::LAB_2:
			break;
		default:
			break;
		}
	}

	inline void Make_DeadBox_LittleDuck(vector<shared_ptr<ITEM>>& Items)
	{
		Items.clear();
		Items.push_back(Make_Item(make_shared<GUN>(), ITEM_TYPE::GUN, TEXT("AK-74U"), ITEM_ID::S_AK74_LV_2, 2, 1, 1, 100, 45));
		Items.back()->strModelPath = Proto::Model_Weapon_AK47;
		
		auto pArmor = make_shared<ARMOR>();
		pArmor->eSlot = ARMOR_SLOT::BODY;
		Make_Item(pArmor, ITEM_TYPE::ARMOR, TEXT("Lv.2 방탄복"), ITEM_ID::ARMORLV2, 2, 1, 1, 100, 45);
		pArmor->strModelPath = Proto::Model_Armor_LV2;
		Items.push_back(pArmor);

		auto pArmor2 = make_shared<ARMOR>();
		pArmor2->eSlot = ARMOR_SLOT::HEAD;
		Make_Item(pArmor2, ITEM_TYPE::ARMOR, TEXT("특공대 헬멧"), ITEM_ID::HELMATLV3, 2, 1, 1);
		pArmor2->strModelPath = Proto::Model_Helmet_LV3;
		Items.push_back(pArmor2);

		if (rand() % 2 == 0) Items.push_back(Make_Item(make_shared<ITEM>(), ITEM_TYPE::MISC, L"레드 코어 조각", ITEM_ID::FLAMINGCORE, 1, rand() % 2 + 1, 99));
		if (rand() % 2 == 0) Items.push_back(Make_Item(make_shared<ITEM>(), ITEM_TYPE::MEDICAL, L"지혈 붕대", ITEM_ID::BANDAGE, 1, 2, 3));
		if (rand() % 2 == 0) Items.push_back(Make_Item(make_shared<ITEM>(), ITEM_TYPE::MISC, L"현금", ITEM_ID::CASH, 1, rand() % 200 + 500, INT_MAX));
	}

	inline void Make_DeadBox_ScavRage(vector<shared_ptr<ITEM>>& Items, LEVEL eLevel = LEVEL::ZEROZONE)
	{
		Items.clear();
		
		switch (eLevel)
		{
		case Client::LEVEL::ZEROZONE:
			Items.push_back(Make_Item(make_shared<MELEE>(), ITEM_TYPE::MELEE, TEXT("정육칼"), ITEM_ID::BUTCHERKNIFE, 1, 1, 1, 100, 100));
			Items.back()->strModelPath = Proto::Model_Weapon_ButcherKnige;

			if (rand() % 2 == 0) Items.push_back(Make_Item(make_shared<ITEM>(), ITEM_TYPE::MISC, L"콜드 코어 조각", ITEM_ID::COLDCORE, 1, 1, 99));
			if (rand() % 2 == 0) Items.push_back(Make_Item(make_shared<ITEM>(), ITEM_TYPE::MISC, L"깃털", ITEM_ID::FEATHER, 1, 1, 99));
			if (rand() % 2 == 0) Items.push_back(Make_Item(make_shared<ITEM>(), ITEM_TYPE::MISC, L"너트", ITEM_ID::NUT, 1, 1, 99));
			if (rand() % 2 == 0) Items.push_back(Make_Item(make_shared<ITEM>(), ITEM_TYPE::MISC, L"배터리", ITEM_ID::BATTERYR6, 1, 1, 99));
			if (rand() % 2 == 0) Items.push_back(Make_Item(make_shared<ITEM>(), ITEM_TYPE::MEDICAL, L"지혈 붕대", ITEM_ID::BANDAGE, 1, 2, 3));
			if (rand() % 2 == 0) Items.push_back(Make_Item(make_shared<ITEM>(), ITEM_TYPE::MISC, L"현금", ITEM_ID::CASH, 1, rand() % 200 + 100, INT_MAX));
			break;
		case Client::LEVEL::LAB_1:
			break;
		case Client::LEVEL::LAB_2:
			break;
		default:
			break;
		}
	}
	inline void Make_DeadBox_LightMan(vector<shared_ptr<ITEM>>& Items, LEVEL eLevel = LEVEL::ZEROZONE)
	{
		Items.clear();

		Items.push_back(Make_Item(make_shared<MELEE>(), ITEM_TYPE::MELEE, TEXT("전투 도끼"), ITEM_ID::AXE, 1, 1, 1, 100, 100));
		Items.back()->strModelPath = Proto::Model_Weapon_Axe;

		if (rand() % 2 == 0) Items.push_back(Make_Item(make_shared<ITEM>(), ITEM_TYPE::MISC, L"콜드 코어 조각", ITEM_ID::COLDCORE, 1, 1, 99));
		if (rand() % 2 == 0) Items.push_back(Make_Item(make_shared<ITEM>(), ITEM_TYPE::MISC, L"깃털", ITEM_ID::FEATHER, 1, 1, 99));
		if (rand() % 2 == 0) Items.push_back(Make_Item(make_shared<ITEM>(), ITEM_TYPE::MISC, L"너트", ITEM_ID::NUT, 1, 1, 99));
		if (rand() % 2 == 0) Items.push_back(Make_Item(make_shared<ITEM>(), ITEM_TYPE::MISC, L"배터리", ITEM_ID::BATTERYR6, 1, 1, 99));
		if (rand() % 2 == 0) Items.push_back(Make_Item(make_shared<ITEM>(), ITEM_TYPE::MEDICAL, L"지혈 붕대", ITEM_ID::BANDAGE, 1, 2, 3));
		if (rand() % 2 == 0) Items.push_back(Make_Item(make_shared<ITEM>(), ITEM_TYPE::MISC, L"현금", ITEM_ID::CASH, 1, rand() % 200 + 100, INT_MAX));

	}
	inline void Make_DeadBox_Usec(vector<shared_ptr<ITEM>>& Items, LEVEL eLevel = LEVEL::ZEROZONE)
	{
		Items.clear();

		switch (eLevel)
		{
		case Client::LEVEL::ZEROZONE:
			Items.push_back(Make_Item(make_shared<GUN>(), ITEM_TYPE::GUN, TEXT("AK-74U"), ITEM_ID::S_AK74_LV_2, 2, 1, 1, 100, 45));
			Items.back()->strModelPath = Proto::Model_Weapon_AK47;

			if (rand() % 2 == 0) Items.push_back(Make_Item(make_shared<ITEM>(), ITEM_TYPE::MISC, L"콜드 코어 조각", ITEM_ID::COLDCORE, 1, 1, 99));
			if (rand() % 2 == 0) Items.push_back(Make_Item(make_shared<ITEM>(), ITEM_TYPE::MISC, L"깃털", ITEM_ID::FEATHER, 1, 1, 99));
			if (rand() % 2 == 0) Items.push_back(Make_Item(make_shared<ITEM>(), ITEM_TYPE::MISC, L"너트", ITEM_ID::NUT, 1, 1, 99));
			if (rand() % 2 == 0) Items.push_back(Make_Item(make_shared<ITEM>(), ITEM_TYPE::MISC, L"배터리", ITEM_ID::BATTERYR6, 1, 1, 99));
			if (rand() % 2 == 0) Items.push_back(Make_Item(make_shared<ITEM>(), ITEM_TYPE::MEDICAL, L"지혈 붕대", ITEM_ID::BANDAGE, 1, 2, 3));
			if (rand() % 2 == 0) Items.push_back(Make_Item(make_shared<ITEM>(), ITEM_TYPE::MISC, L"현금", ITEM_ID::CASH, 1, rand() % 200 + 100, INT_MAX));
			break;
		case Client::LEVEL::LAB_1:
			break;
		case Client::LEVEL::LAB_2:
			break;
		default:
			break;
		}
	}

	inline void Make_DeadBox_Wolf(vector<shared_ptr<ITEM>>& Items, LEVEL eLevel = LEVEL::ZEROZONE)
	{
		Items.clear();

		if (rand() % 5 < 1)  Items.push_back(Make_Item(make_shared<GUN>(), ITEM_TYPE::FOOD, L"호박", ITEM_ID::PUMPKIN, 3, 1, 1));
		
		Items.push_back(Make_Item(make_shared<ITEM>(), ITEM_TYPE::FOOD, L"감자", ITEM_ID::POTATO, 1, 1, 99));
		if (rand() % 2 == 0) Items.push_back(Make_Item(make_shared<ITEM>(), ITEM_TYPE::FOOD, L"오리알", ITEM_ID::EGG, 1, 1, 99));
		if (rand() % 2 == 0) Items.push_back(Make_Item(make_shared<ITEM>(), ITEM_TYPE::FOOD, L"만두", ITEM_ID::DUMPLING, 1, 1, 99));
		if (rand() % 2 == 0) Items.push_back(Make_Item(make_shared<ITEM>(), ITEM_TYPE::FOOD, L"구운 콩 통조림", ITEM_ID::BEANCAN, 1, 1));
	}

	inline void Make_Toolbox(vector<shared_ptr<ITEM>>& Items, LEVEL eLevel = LEVEL::ZEROZONE)
	{
		Items.clear();
		switch (eLevel)
		{
		case Client::LEVEL::ZEROZONE:
			Items.push_back(Make_Item(make_shared<ITEM>(), ITEM_TYPE::MISC, L"목재", ITEM_ID::WOOD, 1, 1, 99));
			if (rand() % 2 == 0) Items.push_back(Make_Item(make_shared<ITEM>(), ITEM_TYPE::MISC, L"금속 조각", ITEM_ID::METALSLICE, 1, 1, 99));
			if (rand() % 2 == 0) Items.push_back(Make_Item(make_shared<ITEM>(), ITEM_TYPE::MISC, L"볼트", ITEM_ID::BOLT, 1, 1, 99));
			if (rand() % 2 == 0) Items.push_back(Make_Item(make_shared<ITEM>(), ITEM_TYPE::MISC, L"너트", ITEM_ID::NUT, 1, 1, 99));
			if (rand() % 2 == 0) Items.push_back(Make_Item(make_shared<ITEM>(), ITEM_TYPE::MISC, L"못", ITEM_ID::HAMMERS, 1, 1, 99));
			if (rand() % 2 == 0) Items.push_back(Make_Item(make_shared<ITEM>(), ITEM_TYPE::MISC, L"무기 부품", ITEM_ID::WEAPONPARTS, 1, 1, 99));
			if (rand() % 2 == 0) Items.push_back(Make_Item(make_shared<ITEM>(), ITEM_TYPE::MISC, L"로프", ITEM_ID::ROPE, 1, 1, 99));
			break;
		case Client::LEVEL::LAB_1:
			break;
		case Client::LEVEL::LAB_2:
			break;
		default:
			break;
		}
	}

	inline void Make_Cratebox(vector<shared_ptr<ITEM>>& Items, LEVEL eLevel = LEVEL::ZEROZONE)
	{
		Items.clear();
		switch (eLevel)
		{
		case Client::LEVEL::ZEROZONE:
			Items.push_back(Make_Item(make_shared<GUN>(), ITEM_TYPE::GUN, TEXT("PM"), ITEM_ID::PST_PM_NORMAL, 1, 1, 1, 100, 45));
			Items.back()->strModelPath = Proto::Model_Weapon_PM;
			Items.push_back(Make_Item(make_shared<ITEM>(), ITEM_TYPE::BULLET, L"S-일반 탄환", ITEM_ID::BULLET_SMG_NORMAL, 2, 20, 320));
			break;
		case Client::LEVEL::LAB_1:
			break;
		case Client::LEVEL::LAB_2:
			break;
		default:
			break;
		}
	}

	inline void Make_Foodbox(vector<shared_ptr<ITEM>>& Items, LEVEL eLevel = LEVEL::ZEROZONE)
	{
		Items.clear();
		switch (eLevel)
		{
		case Client::LEVEL::ZEROZONE:
			Items.push_back(Make_Item(make_shared<ITEM>(), ITEM_TYPE::FOOD, L"감자", ITEM_ID::POTATO, 1, 1, 99));
			if (rand() % 2 == 0) Items.push_back(Make_Item(make_shared<ITEM>(), ITEM_TYPE::FOOD, L"오리알", ITEM_ID::EGG, 1, 1, 99));
			if (rand() % 2 == 0) Items.push_back(Make_Item(make_shared<ITEM>(), ITEM_TYPE::FOOD, L"만두", ITEM_ID::DUMPLING, 1, 1, 99));
			if (rand() % 2 == 0) Items.push_back(Make_Item(make_shared<ITEM>(), ITEM_TYPE::FOOD, L"구운 콩 통조림", ITEM_ID::BEANCAN, 1, 1, 99));
			if (rand() % 2 == 0) Items.push_back(Make_Item(make_shared<ITEM>(), ITEM_TYPE::FOOD, L"물참치 통조림", ITEM_ID::TUNACAN_1, 1, 1, 99));
			if (rand() % 2 == 0) Items.push_back(Make_Item(make_shared<ITEM>(), ITEM_TYPE::FOOD, L"기름참치 통조림", ITEM_ID::TUNACAN_2, 1, 1, 99));
			if (rand() % 2 == 0) Items.push_back(Make_Item(make_shared<ITEM>(), ITEM_TYPE::FOOD, L"탄산수", ITEM_ID::SODA, 1, 1, 99));
			break;
		case Client::LEVEL::LAB_1:
			break;
		case Client::LEVEL::LAB_2:
			break;
		default:
			break;
		}
	}

}