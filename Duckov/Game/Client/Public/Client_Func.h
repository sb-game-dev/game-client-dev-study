#pragma once
#include "Client_Defines.h"

namespace Client
{
	//================================//

	#pragma region ITEM
	#pragma region MAKE_ITEM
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
	#pragma endregion

	#pragma region MAKE_BACKPACK
	inline shared_ptr<BACKPACK> Make_Backpack(shared_ptr<BACKPACK> pBackpack, ITEM_ID eID)
	{
		pBackpack->eItemType = ITEM_TYPE::BACKPACK;
		pBackpack->iTypeID = ETOI(eID);
		pBackpack->iCount = 1;
		pBackpack->iMaxStack = 1;
		pBackpack->bStackable = true;
		

		if (eID == ITEM_ID::BACKPACKLV1)
		{
			pBackpack->fMaxWeightBonus = 5;		// 최대 소지 중량
			pBackpack->iSlotBonus = 8;			// 가방 공간
			pBackpack->strItemName = TEXT("화장품 파우치");
			pBackpack->strModelPath = Proto::Model_BackPack_LV1;
		}
		else if (eID == ITEM_ID::BACKPACKLV2)
		{
			pBackpack->fMaxWeightBonus = 10;	// 최대 소지 중량
			pBackpack->iSlotBonus = 12;			// 가방 공간
			pBackpack->strItemName = TEXT("초등학생 가방");
			pBackpack->strModelPath = Proto::Model_BackPack_LV2;
		}
		else if (eID == ITEM_ID::BACKPACKLV3)
		{
			pBackpack->fMaxWeightBonus = 15;	// 최대 소지 중량
			pBackpack->iSlotBonus = 17;			// 가방 공간
			pBackpack->strItemName = TEXT("여행 가방");
			pBackpack->strModelPath = Proto::Model_BackPack_LV3;
		}


		return pBackpack;
	}
	#pragma endregion

	#pragma region MAKE_BULLET
	inline shared_ptr<BULLET> Make_Bullet(shared_ptr<BULLET> pBullet, ITEM_ID eID, int32_t iCount)
	{
		pBullet->eItemType = ITEM_TYPE::BULLET;
		pBullet->iTypeID = ETOI(eID);
		pBullet->iCount = iCount;
		pBullet->bStackable = true;
		

		if (eID == ITEM_ID::BULLET_SMG_NORMAL)
		{
			pBullet->eBullet_Type = BULLET_TYPE::S;
			pBullet->strItemName = TEXT("S-일반 탄환");
			pBullet->iMaxStack = 320;
		}

		else if (eID == ITEM_ID::BULLET_AR_NORMAL)
		{
			pBullet->eBullet_Type = BULLET_TYPE::AR;
			pBullet->strItemName = TEXT("AR-일반 탄환");
			pBullet->iMaxStack = 240;
		}

		else if (eID == ITEM_ID::BULLET_BR_NORMAL)
		{
			pBullet->eBullet_Type = BULLET_TYPE::L;
			pBullet->strItemName = TEXT("L-일반 탄환");
			pBullet->iMaxStack = 180;
		}

		else if (eID == ITEM_ID::BULLET_SHT_NORMAL)
		{
			pBullet->eBullet_Type = BULLET_TYPE::SHT;
			pBullet->strItemName = TEXT("일반 산탄");
			pBullet->iMaxStack = 80;
		}

		else if (eID == ITEM_ID::BULLET_SNP_NORMAL)
		{
			pBullet->eBullet_Type = BULLET_TYPE::SNP;
			pBullet->strItemName = TEXT("일반 저격탄");
			pBullet->iMaxStack = 30;
		}
		return pBullet;
	}
	#pragma endregion

	#pragma region MAKE_FACEMASK
	inline shared_ptr<FACEMASK> Make_FaceMask(shared_ptr<FACEMASK> pFacemask, ITEM_ID eID)
	{
		pFacemask->eItemType = ITEM_TYPE::FACEMASK;
		pFacemask->iTypeID = ETOI(eID);
		pFacemask->iCount = 1;
		pFacemask->iMaxStack = 1;
		pFacemask->bStackable = false;
		

		if (eID == ITEM_ID::FACEMASK_FLY_EYE)
		{
			pFacemask->fView_Angle = 1.12f;				// 청력

			pFacemask->strItemName = TEXT("파리 안경");
			pFacemask->strModelPath = Proto::Model_FaceMask_FlyMask;
		}

		else if (eID == ITEM_ID::GASMASK_01)
		{

			pFacemask->strItemName = TEXT("방독 마스크");
			pFacemask->strModelPath = Proto::Model_FaceMask_GasMask;
		}

		else if (eID == ITEM_ID::THERMALVISIONGOGGLES)
		{
			pFacemask->bNight_Vision = true;				

			pFacemask->strItemName = TEXT("T-7 열화상 조준경");
			pFacemask->strModelPath = Proto::Model_FaceMask_NightVision;
		}

		return pFacemask;
	}
	#pragma endregion

	#pragma region MAKE_HEADSET
	inline shared_ptr<HEADSET> Make_HeadSet(shared_ptr<HEADSET> pHeadset, ITEM_ID eID)
	{
		pHeadset->eItemType = ITEM_TYPE::HEADSET;
		pHeadset->iTypeID = ETOI(eID);
		pHeadset->iCount = 1;
		pHeadset->iMaxStack = 1;
		pHeadset->bStackable = false;
		

		if (eID == ITEM_ID::HEADSETLV1)
		{
			pHeadset->fHearing_Ability = 0.3f;				// 청력

			pHeadset->strItemName = TEXT("헤드폰");
			pHeadset->strModelPath = Proto::Model_Headset_LV0;
		}

		else if (eID == ITEM_ID::HEADSETLV2)
		{
			pHeadset->fHearing_Ability = 1.f;				// 청력

			pHeadset->strItemName = TEXT("오렌지 헤드폰");
			pHeadset->strModelPath = Proto::Model_Headset_LV1;
		}

		return pHeadset;
	}
	#pragma endregion

	#pragma region MAKE_BODYARMOR
	inline shared_ptr<Armor> Make_BodyArmor(shared_ptr<Armor> pBodyArmor, ITEM_ID eID)
	{
		pBodyArmor->eSlot = ARMOR_SLOT::BODY;
		pBodyArmor->eItemType = ITEM_TYPE::ARMOR;
		pBodyArmor->iTypeID = ETOI(eID);
		pBodyArmor->iCount = 1;
		pBodyArmor->iMaxStack = 1;
		pBodyArmor->bStackable = false;
		
		pBodyArmor->fMaxDurability = 100;
		pBodyArmor->fDurability = 100;

		if (eID == ITEM_ID::ARMORLV2)
		{
			pBodyArmor->fArmorLevel = 2.f;				// 방어력

			pBodyArmor->strItemName = TEXT("Lv.2 방탄복");
			pBodyArmor->strModelPath = Proto::Model_Armor_LV2;
		}

		else if (eID == ITEM_ID::ARMORLV3)
		{
			pBodyArmor->fArmorLevel = 3.f;				// 방어력

			pBodyArmor->strItemName = TEXT("Lv.3 방탄복");
			pBodyArmor->strModelPath = Proto::Model_Armor_LV3;
		}

		return pBodyArmor;
	}
	#pragma endregion

	#pragma region MAKE_HELMET
	inline shared_ptr<Armor> Make_Helmet(shared_ptr<Armor> pHelmet, ITEM_ID eID)
	{
		pHelmet->eSlot = ARMOR_SLOT::HEAD;
		pHelmet->eItemType = ITEM_TYPE::ARMOR;
		pHelmet->iTypeID = ETOI(eID);
		pHelmet->iCount = 1;
		pHelmet->iMaxStack = 1;
		pHelmet->bStackable = false;

		pHelmet->fMaxDurability = 100;
		pHelmet->fDurability = 100;

		if (eID == ITEM_ID::HELMATLV2)
		{
			pHelmet->fArmorLevel = 2.f;				// 방어력

			pHelmet->strItemName = TEXT("구식 철모");
			pHelmet->strModelPath = Proto::Model_Helmet_LV2;
		}
		else if (eID == ITEM_ID::HELMATLV3)
		{
			pHelmet->fArmorLevel = 3.f;				// 방어력

			pHelmet->strItemName = TEXT("특공대 헬멧");
			pHelmet->strModelPath = Proto::Model_Helmet_LV3;
		}

		return pHelmet;
	}
	#pragma endregion

	#pragma region MAKE_MELEE
	inline shared_ptr<MELEE> Make_Melee(shared_ptr<MELEE> pMelee, ITEM_ID eID)
	{
		pMelee->eItemType = ITEM_TYPE::MELEE;
		pMelee->iTypeID = ETOI(eID);
		pMelee->iCount = 1;
		pMelee->iMaxStack = 1;
		pMelee->bStackable = false;

		pMelee->fMaxDurability = 100;
		pMelee->fDurability = 100;

		if (eID == ITEM_ID::AXE)
		{
			pMelee->fDamage = 40.f;			// 공격력

			pMelee->strItemName = TEXT("전투 도끼");
			pMelee->strModelPath = Proto::Model_Weapon_Axe;
		}

		else if (eID == ITEM_ID::PIGKNIFE)
		{
			pMelee->fDamage = 40.f;			// 공격력

			pMelee->strItemName = TEXT("정육칼");
			pMelee->strModelPath = Proto::Model_Weapon_PigKnife;
		}
		return pMelee;
	}
	#pragma endregion

	#pragma region MAKE_GUN
	inline shared_ptr<GUN> Make_Gun(shared_ptr<GUN> pGun, ITEM_ID eID)
	{
		pGun->eItemType = ITEM_TYPE::GUN;
		pGun->iTypeID = ETOI(eID);
		pGun->iCount = 1;
		pGun->iMaxStack = 1;
		pGun->bStackable = false;

		pGun->fMaxDurability = 100;
		pGun->fDurability = 100;

		if (eID == ITEM_ID::PST_PM_NORMAL)
		{
			pGun->eBulletType = BULLET_TYPE::S;	// 탄환 종류 { S, AR, L, SHT, SNP}
			pGun->fDamage = 12.5f;			// 공격력
			pGun->iMagazineSize = 8;		// 탄창 용량
			pGun->fFireRate = 9.33f;		// 발사 속도
			pGun->fReloadTime = 1.8f;		// 재장전 시간

			pGun->strItemName = TEXT("PM");
			pGun->strModelPath = Proto::Model_Weapon_PM;
		}
		else if (eID == ITEM_ID::L_AK47_LV_2)
		{
			pGun->eBulletType = BULLET_TYPE::AR;	// 탄환 종류 { S, AR, L, SHT, SNP}
			pGun->fDamage = 16.f;			// 공격력
			pGun->iMagazineSize = 30;		// 탄창 용량
			pGun->fFireRate = 10.f;			// 발사 속도
			pGun->fReloadTime = 3.f;		// 재장전 시간

			pGun->strItemName = TEXT("AK-47");
			pGun->strModelPath = Proto::Model_Weapon_AK47;
		}
		else if (eID == ITEM_ID::BR_SKS_NORMAL)
		{
			pGun->eBulletType = BULLET_TYPE::L;	// 탄환 종류 { S, AR, L, SHT, SNP}
			pGun->fDamage = 18.f;			// 공격력
			pGun->iMagazineSize = 10;		// 탄창 용량
			pGun->fFireRate = 5.6f;			// 발사 속도
			pGun->fReloadTime = 0.35f;		// 재장전 시간

			pGun->strItemName = TEXT("SKS-45");
			pGun->strModelPath = Proto::Model_Weapon_SKS;
		}
		else if (eID == ITEM_ID::SHOT_MP155_LV_2)
		{
			pGun->eBulletType = BULLET_TYPE::SHT;	// 탄환 종류 { S, AR, L, SHT, SNP}
			pGun->fDamage = 55.f;			// 공격력
			pGun->iMagazineSize = 8;		// 탄창 용량
			pGun->fFireRate = 0.4f;			// 발사 속도

			pGun->strItemName = TEXT("MP-155");
			pGun->strModelPath = Proto::Model_Weapon_MP155;
		}
		else if (eID == ITEM_ID::SNIPER_M700_NORMAL)
		{
			pGun->eBulletType = BULLET_TYPE::SNP;	// 탄환 종류 { S, AR, L, SHT, SNP}
			pGun->fDamage = 227.f;			// 공격력
			pGun->iMagazineSize = 10;		// 탄창 용량
			pGun->fFireRate = 0.67f;		// 발사 속도
			pGun->fReloadTime = 4.f;		// 재장전 시간

			pGun->strItemName = TEXT("M700");
			pGun->strModelPath = Proto::Model_Weapon_M700;
		}
		return pGun;
	}
	#pragma endregion
	#pragma endregion

	//================================//

	#pragma region DEADBOX
	#pragma region MAKE_DEADBOX_SCAV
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
	#pragma endregion

	#pragma region MAKE_DEADBOX_LITTLEDUCK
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
	#pragma endregion

	#pragma region MAKE_DEADBOX_SCAVRAGE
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
	#pragma endregion

	#pragma region MAKE_DEADBOX_LIGHTMAN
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
	#pragma endregion
	
	#pragma region MAKE_DEADBOX_USEC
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
	#pragma endregion

	#pragma region MAKE_DEADBOX_WOLF
	inline void Make_DeadBox_Wolf(vector<shared_ptr<ITEM>>& Items, LEVEL eLevel = LEVEL::ZEROZONE)
	{
		Items.clear();

		if (rand() % 5 < 1)  Items.push_back(Make_Item(make_shared<GUN>(), ITEM_TYPE::FOOD, L"호박", ITEM_ID::PUMPKIN, 3, 1, 1));
		
		Items.push_back(Make_Item(make_shared<ITEM>(), ITEM_TYPE::FOOD, L"감자", ITEM_ID::POTATO, 1, 1, 99));
		if (rand() % 2 == 0) Items.push_back(Make_Item(make_shared<ITEM>(), ITEM_TYPE::FOOD, L"오리알", ITEM_ID::EGG, 1, 1, 99));
		if (rand() % 2 == 0) Items.push_back(Make_Item(make_shared<ITEM>(), ITEM_TYPE::FOOD, L"만두", ITEM_ID::DUMPLING, 1, 1, 99));
		if (rand() % 2 == 0) Items.push_back(Make_Item(make_shared<ITEM>(), ITEM_TYPE::FOOD, L"구운 콩 통조림", ITEM_ID::BEANCAN, 1, 1));
	}
	#pragma endregion
	#pragma endregion

	//================================//

	#pragma region LOOTBOX
	#pragma region MAKE_TOOLBOX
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
	#pragma endregion

	#pragma region MAKE_CRATEBOX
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
	#pragma endregion

	#pragma region MAKE_FOODBOX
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
	#pragma endregion
	#pragma endregion
	
	//================================//

	#pragma region SPAWN
	#pragma region SPAWN_SPECIALOBJECT
	inline bool_t Spawn_SpecialObject(const MAPFILE_ENTRY& Entry, uint32_t iLevelIndex, const wstring_t& strLayerTag, const wstring_t& strModelTag, const wstring_t& PrototypeTag, void* pArg = nullptr)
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
	#pragma endregion

	#pragma region SPAWN_LOOTBOX
	inline shared_ptr<CPrototype> Spawn_LootBox(const MAPFILE_ENTRY& Entry, uint32_t iLevelIndex, const wstring_t& strLayerTag, void* pArg = nullptr)
	{
		uint32_t iNumObject = {};

		while (CGameInstance::Get().Find_GameObject(iLevelIndex, strLayerTag, Proto::Obj_LootBox + to_wstring(iNumObject)))
			++iNumObject;
		auto pCloneItemBox = CGameInstance::Get().Clone_Prototype(iLevelIndex, Proto::Obj_LootBox, pArg);
		CGameInstance::Get().Add_GameObject(iLevelIndex, strLayerTag, Proto::Obj_LootBox + to_wstring(iNumObject), dynamic_pointer_cast<CGameObject>(pCloneItemBox));

		return pCloneItemBox;
	}
	#pragma endregion
	#pragma endregion

	//================================//
}