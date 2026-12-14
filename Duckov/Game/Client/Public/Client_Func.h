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