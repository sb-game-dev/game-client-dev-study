#pragma once

namespace Client
{
	/* =========================================================
	*  원형(Prototype) 태그 : Add_Prototype / Add_Component / Add_GameObject의 원형 인자
	* ========================================================= */
	namespace Proto
	{
		// ---------- Texture ----------
		inline constexpr const wchar_t* Texture_BackGround = L"Prototype_Component_Texture_BackGround";
		inline constexpr const wchar_t* Texture_DialogueBubble = L"Prototype_Component_Texture_DialogueBubble";
		inline constexpr const wchar_t* Texture_InteractBigCircle = L"Prototype_Component_Texture_InteractBigCircle";
		inline constexpr const wchar_t* Texture_InteractSmallCircle = L"Prototype_Component_Texture_InteractSmallCircle";
		inline constexpr const wchar_t* Texture_Mouse = L"Prototype_Component_Texture_Mouse";
		inline constexpr const wchar_t* Texture_ItemIcons = L"Prototype_Component_Texture_ItemIcons";
		inline constexpr const wchar_t* Texture_SelectOptionArrow = L"Prototype_Component_Texture_SelectOptionArrow";
		inline constexpr const wchar_t* Texture_EquipIcon = L"Prototype_Component_Texture_EquipIcon";
		inline constexpr const wchar_t* Texture_MoneyIcon = L"Prototype_Component_Texture_MoneyIcon";
		inline constexpr const wchar_t* Texture_MenuTabIcon = L"Prototype_Component_Texture_MenuTabIcon";
		inline constexpr const wchar_t* Texture_MiniMapIcon = L"Prototype_Component_Texture_MiniMapIcon";
		inline constexpr const wchar_t* Texture_MiniMapPlayerIcon = L"Prototype_Component_Texture_MiniMapPlayerIcon";
		inline constexpr const wchar_t* Texture_HUDIcons = L"Prototype_Component_Texture_HUDIcons";
		inline constexpr const wchar_t* Texture_Cube = L"Prototype_Component_Texture_Cube";
		inline constexpr const wchar_t* Texture_Hill = L"Prototype_Component_Texture_Hill";
		inline constexpr const wchar_t* Texture_Wave = L"Prototype_Component_Texture_Wave";
		inline constexpr const wchar_t* Texture_Tree = L"Prototype_Component_Texture_Tree";
		inline constexpr const wchar_t* Texture_SkyBox = L"Prototype_Component_Texture_SkyBox";
		inline constexpr const wchar_t* Texture_Mirror = L"Prototype_Component_Texture_Mirror";
		inline constexpr const wchar_t* Texture_Terrain_Blend = L"Prototype_Component_Texture_Terrain_Blend";
		inline constexpr const wchar_t* Texture_Terrain_Layer = L"Prototype_Component_Texture_Terrain_Layer";

		// ---------- VIBuffer ----------
		inline constexpr const wchar_t* VIBuffer_Rect = L"Prototype_Component_VIBuffer_Rect";
		inline constexpr const wchar_t* VIBuffer_Cube = L"Prototype_Component_VIBuffer_Cube";
		inline constexpr const wchar_t* VIBuffer_Pyramid = L"Prototype_Component_VIBuffer_Pyramid";
		inline constexpr const wchar_t* VIBuffer_Terrain = L"Prototype_Component_VIBuffer_Terrain";

		// ---------- Shader : VtxTex ----------
		inline constexpr const wchar_t* VS_VTXTEX = L"Prototype_Component_VS_VTXTEX";
		inline constexpr const wchar_t* VS_VTXTEX_UI = L"Prototype_Component_VS_VTXTEX_UI";
		inline constexpr const wchar_t* VS_VTXTEX_INSTANCE = L"Prototype_Component_VS_VTXTEX_INSTANCE";
		inline constexpr const wchar_t* VS_VTXTEX_INSTANCE_UI = L"Prototype_Component_VS_VTXTEX_INSTANCE_UI";
		inline constexpr const wchar_t* VS_CUBE = L"Prototype_Component_VS_CUBE";
		inline constexpr const wchar_t* VS_CUBE_SKY = L"Prototype_Component_VS_CUBE_SKY";
		inline constexpr const wchar_t* VS_TRAIL = L"Prototype_Component_VS_TRAIL";
		inline constexpr const wchar_t* PS_VTXTEX = L"Prototype_Component_PS_VTXTEX";
		inline constexpr const wchar_t* PS_VTXTEX_NOLIGHT = L"Prototype_Component_PS_VTXTEX_NOLIGHT";
		inline constexpr const wchar_t* PS_VTXTEX_SHADOW = L"Prototype_Component_PS_VTXTEX_SHADOW";
		inline constexpr const wchar_t* PS_CUBE = L"Prototype_Component_PS_CUBE";
		inline constexpr const wchar_t* PS_CUBE_SKY = L"Prototype_Component_PS_CUBE_SKY";
		inline constexpr const wchar_t* PS_CUBE_SHADOW = L"Prototype_Component_PS_CUBE_SHADOW";
		inline constexpr const wchar_t* PS_TRAIL= L"Prototype_Component_PS_TRAIL";

		// ---------- Shader : VtxCol ----------
		inline constexpr const wchar_t* VS_VTXCOL = L"Prototype_Component_VS_VTXCOL";
		inline constexpr const wchar_t* VS_VTXCOL_UI = L"Prototype_Component_VS_VTXCOL_UI";
		inline constexpr const wchar_t* PS_VTXCOL = L"Prototype_Component_PS_VTXCOL";
		inline constexpr const wchar_t* PS_VTXCOL_SCOPE = L"Prototype_Component_PS_VTXCOL_SCOPE";
		inline constexpr const wchar_t* PS_VTXCOL_SHADOW = L"Prototype_Component_PS_VTXCOL_SHADOW";
		inline constexpr const wchar_t* PS_VTXCOL_OCCLUDED = L"Prototype_Component_PS_VTXCOL_OCCLUDEDPLAYER";
		inline constexpr const wchar_t* PS_VTXCOL_OCCLUDED_ENEMY = L"Prototype_Component_PS_VTXCOL_OCCLUDEDENEMY";

		// ---------- Shader : Terrain / UI ----------
		inline constexpr const wchar_t* VS_TERRAIN = L"Prototype_Component_VS_TERRAIN";
		inline constexpr const wchar_t* PS_TERRAIN = L"Prototype_Component_PS_TERRAIN";
		inline constexpr const wchar_t* VS_UI = L"Prototype_Component_VS_UI";
		inline constexpr const wchar_t* PS_UI = L"Prototype_Component_PS_UI";
		inline constexpr const wchar_t* VS_UI_CIRCLE = L"Prototype_Component_VS_UI_CIRCLE";
		inline constexpr const wchar_t* PS_UI_CIRCLE = L"Prototype_Component_PS_UI_CIRCLE";

		// ---------- Shader : Model ----------
		inline constexpr const wchar_t* VS_MODEL = L"Prototype_Component_VS_MODEL";
		inline constexpr const wchar_t* VS_ANIM_MODEL = L"Prototype_Component_VS_ANIM_MODEL";
		inline constexpr const wchar_t* VS_ANIM_MODEL_OUTLINE = L"Prototype_Component_VS_ANIM_MODEL_OUTLINE";
		inline constexpr const wchar_t* VS_MODEL_INSTANCE = L"Prototype_Component_VS_MODEL_INSTANCE";
		inline constexpr const wchar_t* PS_MODEL = L"Prototype_Component_PS_MODEL";
		inline constexpr const wchar_t* PS_CHARACTER = L"Prototype_Component_PS_CHARACTER";
		inline constexpr const wchar_t* PS_MODEL_EMBER = L"Prototype_Component_PS_Model_Ember";
		inline constexpr const wchar_t* PS_MODEL_SANDBAG= L"Prototype_Component_PS_Model_SandBag";

		// ---------- Model ----------
		// 값은 Normalize_AssetPath()를 거친 경로(소문자, Resource 루트 제외) 그대로 둔다.
		// StaticProp::Change_Model / 맵툴 콤보(Get_ModelTags) / 씬 파일이 이 경로로 원형을 찾기 때문.
		inline constexpr const wchar_t* Model_Duck = L"characters/s12_duckv2_2/s12_duckv2_2.bin";
		inline constexpr const wchar_t* Model_TargetDummy = L"characters/charactermodel_dummy_1/charactermodel_dummy_1.bin";
		inline constexpr const wchar_t* Model_SandBag = L"mapprops/base/main/prop_sandbagwall_break.bin";
		inline constexpr const wchar_t* Model_Boss_Wu = L"characters/0_charactermodel_boss_wu/0_charactermodel_boss_wu.bin";
		inline constexpr const wchar_t* Model_Tree_01 = L"mesh/tree/pfb_tree_01_1.bin";
		inline constexpr const wchar_t* Model_Container_Back = L"mesh/sm_container/sm_container_back.bin";
		inline constexpr const wchar_t* Model_Container_Ceiling = L"mesh/sm_container/sm_container_ceiling.bin";
		inline constexpr const wchar_t* Model_Container_Ground = L"mesh/sm_container/sm_container_ground.bin";
		inline constexpr const wchar_t* Model_Container_L = L"mesh/sm_container/sm_container_l.bin";
		inline constexpr const wchar_t* Model_Container_R = L"mesh/sm_container/sm_container_r.bin";
		inline constexpr const wchar_t* Model_Weapon_AK47 = L"mesh/weapons/guns/ig_gun_ak47.bin";
		inline constexpr const wchar_t* Model_Weapon_M700 = L"mesh/weapons/guns/ig_gun_m700.bin";
		inline constexpr const wchar_t* Model_Weapon_PM = L"mesh/weapons/guns/ig_gun_pm.bin";
		inline constexpr const wchar_t* Model_Weapon_SKS = L"mesh/weapons/guns/ig_gun_sks.bin";
		inline constexpr const wchar_t* Model_Weapon_MP155 = L"mesh/weapons/guns/ig_gun_mp155.bin";

		inline constexpr const wchar_t* Model_Weapon_Axe = L"mesh/weapons/melee_handheld/meleeweaponagent_axe.bin";
		inline constexpr const wchar_t* Model_Weapon_ButcherKnige = L"mesh/weapons/melee_handheld/meleeweaponagent_butcherknife.bin";
		inline constexpr const wchar_t* Model_Weapon_PigKnife = L"mesh/weapons/melee_handheld/meleeweaponagent_pigknife.bin";

		inline constexpr const wchar_t* Model_Helmet_LV1 = L"mesh/equipment/helmet/ig_helmat_lv1.bin";
		inline constexpr const wchar_t* Model_Helmet_LV2 = L"mesh/equipment/helmet/ig_helmat_lv2.bin";
		inline constexpr const wchar_t* Model_Helmet_LV3 = L"mesh/equipment/helmet/ig_helmat_lv3.bin";
		inline constexpr const wchar_t* Model_Helmet_LV4 = L"mesh/equipment/helmet/ig_helmat_lv4.bin";
		inline constexpr const wchar_t* Model_Helmet_LV5 = L"mesh/equipment/helmet/ig_helmat_lv5.bin";

		inline constexpr const wchar_t* Model_Armor_LV1 = L"mesh/equipment/armor/ig_armor_lv1.bin";
		inline constexpr const wchar_t* Model_Armor_LV2 = L"mesh/equipment/armor/ig_armor_lv2.bin";
		inline constexpr const wchar_t* Model_Armor_LV3 = L"mesh/equipment/armor/ig_armor_lv3.bin";
		inline constexpr const wchar_t* Model_Armor_LV4 = L"mesh/equipment/armor/ig_armor_lv4.bin";
		inline constexpr const wchar_t* Model_Armor_LV5 = L"mesh/equipment/armor/ig_armor_lv5.bin";

		inline constexpr const wchar_t* Model_BackPack_LV1 = L"mesh/equipment/backpack/ig_backpack_lv1.bin";
		inline constexpr const wchar_t* Model_BackPack_LV2 = L"mesh/equipment/backpack/ig_backpack_lv2.bin";
		inline constexpr const wchar_t* Model_BackPack_LV3 = L"mesh/equipment/backpack/ig_backpack_lv3.bin";

		inline constexpr const wchar_t* Model_Headset_LV0 = L"mesh/equipment/headset/ig_headset_lv0.bin";
		inline constexpr const wchar_t* Model_Headset_LV1 = L"mesh/equipment/headset/ig_headset_lv1v2.bin";

		inline constexpr const wchar_t* Model_FaceMask_FlyMask = L"mesh/equipment/facemask/ig_fackmask_flymask.bin";
		inline constexpr const wchar_t* Model_FaceMask_GasMask = L"mesh/equipment/facemask/ig_fackmask_gasmask_01.bin";
		inline constexpr const wchar_t* Model_FaceMask_NightVision = L"mesh/equipment/facemask/ig_fackmask_themal.bin";

		inline constexpr const wchar_t* Model_BaseTerrain1 = L"levels/05_base_scenev2/05_base_scenev2_map.bin";
		inline constexpr const wchar_t* Model_BaseTerrain2 = L"levels/05_base_scenev2/05_base_scenev2_map.bin";

		inline constexpr const wchar_t* Model_LabTerrain1 = L"levels/31_level_jlab_1/31_level_jlab_1_map.bin";
		inline constexpr const wchar_t* Model_LabTerrain2 = L"levels/32_level_jlab_2/32_level_jlab_2_map.bin";

		inline constexpr const wchar_t* Model_Wolf = L"mapprops/zerozone/0_charactermodel_beast_template.bin";
		inline constexpr const wchar_t* Model_LittleDuck = L"mapprops/zerozone/charactermodel_duck_boss_1.bin";
		inline constexpr const wchar_t* Model_LightMan = L"mapprops/zerozone/charactermodel_duck_lightman.bin";
		inline constexpr const wchar_t* Model_Scav = L"mapprops/zerozone/charactermodel_duck_scav.bin";
		inline constexpr const wchar_t* Model_ScavRage = L"mapprops/zerozone/charactermodel_duck_scavrage.bin";
		inline constexpr const wchar_t* Model_Usec = L"mapprops/zerozone/charactermodel_duck_usec.bin";


		inline constexpr const wchar_t* Model_BBQ = L"prefabs/lootboxes/lootbox_enemydie_template.bin";
		inline constexpr const wchar_t* Model_DeadBox = L"prefabs/lootboxes/lootbox_enemydie_box.bin";

		inline constexpr const wchar_t* Model_Gate_LabGate = L"mapprops/zerozone/fence_barbedwire_d_labgate.bin";
		inline constexpr const wchar_t* Model_Gate_Fabric = L"mapprops/zerozone/fence_barbedwire_h_fabric.bin";

		// ---------- 회전문 모델 (Lab1) ----------
		inline constexpr const wchar_t* Model_Door_Lab_A = L"mapprops/lab/lab1/door_a.bin";						// 철문 (door_d와 양문 한 쌍)
		inline constexpr const wchar_t* Model_Door_Lab_B = L"mapprops/lab/lab1/door_b.bin";						// 철문 (A와 같은 형태, 색만 다름)
		inline constexpr const wchar_t* Model_Door_Lab_C = L"mapprops/lab/lab1/door_c.bin";						// 큰 철문 (높이 2.56)
		inline constexpr const wchar_t* Model_Door_Lab_D = L"mapprops/lab/lab1/door_d.bin";						// 철문 (A의 거울상)
		inline constexpr const wchar_t* Model_Door_Lab_E = L"mapprops/lab/lab1/door_e.bin";						// 일반 문 (문틀은 door_f, 정적)
		inline constexpr const wchar_t* Model_Door_Lab_Toilet_A = L"mapprops/lab/lab1/door_toiletdoor_a.bin";	// 화장실 칸막이 문 (문짝이 -Z쪽)
		inline constexpr const wchar_t* Model_Door_Lab_Toilet_B = L"mapprops/lab/lab1/door_toiletdoor_b.bin";	// 화장실 칸막이 문 (색만 다름)

		// ---------- 텐트 모델 (Lab1) ----------
		inline constexpr const wchar_t* Model_Tent_Lab_A = L"mapprops/lab/lab1/building_tent_a.bin";
		inline constexpr const wchar_t* Model_Tent_Lab_B = L"mapprops/lab/lab1/building_tent_b.bin";
		inline constexpr const wchar_t* Model_Tent_Lab_C = L"mapprops/lab/lab1/building_tent_c.bin";
		inline constexpr const wchar_t* Model_Tent_Lab_D = L"mapprops/lab/lab1/building_tent_d.bin";

		// ---------- LootBox 모델 (ZeroZone) ----------
		inline constexpr const wchar_t* Model_LootBox_Food = L"mapprops/zerozone/box_bulletbox_c.bin";          // 음식 상자
		inline constexpr const wchar_t* Model_LootBox_Ammo = L"mapprops/zerozone/box_bulletbox_b.bin";          // 탄약 상자
		inline constexpr const wchar_t* Model_LootBox_Weapon = L"mapprops/zerozone/box_lootbox_b.bin";          // 무기 상자
		inline constexpr const wchar_t* Model_LootBox_WeaponCrate = L"mapprops/zerozone/prop_weapons_b.bin";    // 무기 상자 (큰 것)
		inline constexpr const wchar_t* Model_LootBox_Toolbox = L"mapprops/zerozone/box_toolbox_c.bin";         // 공구함
		inline constexpr const wchar_t* Model_LootBox_Crate = L"mapprops/zerozone/prop_starter.bin";            // 상자
		inline constexpr const wchar_t* Model_LootBox_Medical = L"mapprops/zerozone/box_medicalbag_a.bin";      // 약품 상자
		inline constexpr const wchar_t* Model_LootBox_Tactical = L"mapprops/zerozone/box_technicalsuppliesbox_b.bin"; // 전술 물자 상자
		inline constexpr const wchar_t* Model_LootBox_Cabinet = L"mapprops/zerozone/furniture_locker_b.bin";    // 캐비닛
		inline constexpr const wchar_t* Model_LootBox_Safe_A = L"mapprops/zerozone/box_safe_a.bin";             // 금고
		inline constexpr const wchar_t* Model_LootBox_Safe_B = L"mapprops/zerozone/box_safe_b.bin";             // 금고

		// ---------- Collider ----------
		inline constexpr const wchar_t* Cube_Collider = L"Prototype_Component_Cube_Collider";

		// ---------- Navigation ----------
		inline constexpr const wchar_t* Base1_Navigation = L"Prototype_Component_Base1Navigation";
		inline constexpr const wchar_t* Base2_Navigation = L"Prototype_Component_Base2Navigation";
		inline constexpr const wchar_t* ZeroZone_Navigation = L"Prototype_Component_ZeroZone1Navigation";
		inline constexpr const wchar_t* Lab1_Navigation = L"Prototype_Component_Lab1Navigation";
		inline constexpr const wchar_t* Lab2_Navigation = L"Prototype_Component_Lab2Navigation";


		// ---------- GameObject 원형 ----------
		inline constexpr const wchar_t* Obj_BackGround = L"Prototype_GameObject_BackGround";
		inline constexpr const wchar_t* Obj_Player = L"Prototype_GameObject_Player";
		inline constexpr const wchar_t* Obj_TargetDummy = L"Prototype_GameObject_TargetDummy";
		inline constexpr const wchar_t* Obj_LittleDuck = L"Prototype_GameObject_LittleDuck";
		inline constexpr const wchar_t* Obj_DeadBox = L"Prototype_GameObject_DeadBox";
		inline constexpr const wchar_t* Obj_ItemBox_Manager = L"Prototype_GameObject_ItemBox_Manager";
		inline constexpr const wchar_t* Obj_LootBox = L"Prototype_GameObject_ItemBox";
		inline constexpr const wchar_t* Obj_Body_Player = L"Prototype_GameObject_Player_Body";
		inline constexpr const wchar_t* Obj_Body_TargetDummy = L"Prototype_GameObject_Body_TargetDummy";
		inline constexpr const wchar_t* Obj_LevelTrigger = L"Prototype_GameObject_LevelTrigger";
		inline constexpr const wchar_t* Obj_InteractBigCircle = L"Prototype_GameObject_InteractBigCircle";
		inline constexpr const wchar_t* Obj_InteractSmallCircle = L"Prototype_GameObject_InteractSmallCircle";
		inline constexpr const wchar_t* Obj_SelectOption = L"Prototype_GameObject_SelectOption";
		inline constexpr const wchar_t* Obj_Helmet_TargetDummy = L"Prototype_GameObject_HelmetTargetDummy";
		inline constexpr const wchar_t* Obj_Armor_TargetDummy = L"Prototype_GameObject_ArmorTargetDummy";
		inline constexpr const wchar_t* Obj_Weapon_TargetDummy = L"Prototype_GameObject_WeaponTargetDummy";
		inline constexpr const wchar_t* Obj_Weapon = L"Prototype_GameObject_Weapon";
		inline constexpr const wchar_t* Obj_Helmet = L"Prototype_GameObject_Helmet";
		inline constexpr const wchar_t* Obj_Armor = L"Prototype_GameObject_Armor";
		inline constexpr const wchar_t* Obj_BackPack = L"Prototype_GameObject_BackPack";
		inline constexpr const wchar_t* Obj_Headset = L"Prototype_GameObject_Headset";
		inline constexpr const wchar_t* Obj_FaceMask = L"Prototype_GameObject_FaceMask";
		inline constexpr const wchar_t* Obj_Cube = L"Prototype_GameObject_Cube";
		inline constexpr const wchar_t* Obj_Cube_Instance = L"Prototype_GameObject_Cube_Instance";
		inline constexpr const wchar_t* Obj_SkyBox = L"Prototype_GameObject_SkyBox";
		inline constexpr const wchar_t* Obj_Hill = L"Prototype_GameObject_Hill";
		inline constexpr const wchar_t* Obj_Wave = L"Prototype_GameObject_Wave";
		inline constexpr const wchar_t* Obj_Fog = L"Prototype_GameObject_Fog";
		inline constexpr const wchar_t* Obj_Mirror = L"Prototype_GameObject_Mirror";
		inline constexpr const wchar_t* Obj_Tree = L"Prototype_GameObject_Tree";
		inline constexpr const wchar_t* Obj_Client_Mouse = L"Prototype_GameObject_Client_Mouse";
		inline constexpr const wchar_t* Obj_Scope = L"Prototype_GameObject_Scope";
		inline constexpr const wchar_t* Obj_Inven = L"Prototype_GameObject_Inven";
		inline constexpr const wchar_t* Obj_HUD = L"Prototype_GameObject_HUD";
		inline constexpr const wchar_t* Obj_UI_HpBar = L"Prototype_GameObject_UI_HpBar";
		inline constexpr const wchar_t* Obj_UI_DialogeBubble = L"Prototype_GameObject_UI_DialogeBubble";
		inline constexpr const wchar_t* Obj_UI_StaminaRing = L"Prototype_GameObject_UI_StaminaRing";
		inline constexpr const wchar_t* Obj_QuaterViewCam = L"Prototype_GameObject_QuaterViewCam";
		inline constexpr const wchar_t* Obj_SandBag = L"Prototype_GameObject_SandBag";
		inline constexpr const wchar_t* Obj_Wolf = L"Prototype_GameObject_Wolf";
		inline constexpr const wchar_t* Obj_FreeCam = L"Prototype_GameObject_FreeCam";
		inline constexpr const wchar_t* Obj_MapToolCam = L"Prototype_GameObject_MapToolCam";
		inline constexpr const wchar_t* Obj_StaticProp = L"Prototype_GameObject_StaticProp";
		inline constexpr const wchar_t* Obj_Bullet = L"Prototype_GameObject_Bullet";
		inline constexpr const wchar_t* Obj_Bullet_Manager = L"Prototype_GameObject_BulletManager";
		inline constexpr const wchar_t* Obj_Tree_Instance = L"Prototype_GameObject_Tree_Instance";

		inline constexpr const wchar_t* Obj_BaseTerrain1 = L"Prototype_GameObject_BaseTerrain1";
		inline constexpr const wchar_t* Obj_LabTerrain1 = L"Prototype_GameObject_LabTerrain1";
		inline constexpr const wchar_t* Obj_LabTerrain2 = L"Prototype_GameObject_LabTerrain2";


		inline constexpr const wchar_t* Obj_Door_Swing = L"Prototype_GameObject_Door_Swing";
		inline constexpr const wchar_t* Obj_Door_Double = L"Prototype_GameObject_Door_Double";

		inline constexpr const wchar_t* Obj_Roof_Cutaway = L"Prototype_GameObject_Roof_Cutaway";
	}

	/* =========================================================
	*  사본(GameObject) 태그 : Add_GameObject의 마지막 인자 / Find_GameObject
	* ========================================================= */
	namespace GO
	{
		inline constexpr const wchar_t* BackGround = L"GameObject_BackGround";
		inline constexpr const wchar_t* Player = L"GameObject_Player";
		inline constexpr const wchar_t* Bullet_Manager = L"GameObject_BulletManager";
		inline constexpr const wchar_t* TargetDummy = L"GameObject_TargetDummy";
		inline constexpr const wchar_t* LittleDuck = L"GameObject_LittleDuck";
		inline constexpr const wchar_t* LevelTrigger = L"GameObject_LevelTrigger";
		inline constexpr const wchar_t* Cube = L"GameObject_Cube";          // 뒤에 번호 붙여서 사용
		inline constexpr const wchar_t* Cube_Instance = L"GameObject_Cube_Instance";
		inline constexpr const wchar_t* SkyBox = L"GameObject_SkyBox";
		inline constexpr const wchar_t* Hill = L"GameObject_Hill";
		inline constexpr const wchar_t* Wave = L"GameObject_Wave";
		inline constexpr const wchar_t* Fog = L"GameObject_Fog";
		inline constexpr const wchar_t* Mirror = L"GameObject_Mirror";
		inline constexpr const wchar_t* Tree = L"GameObject_Tree";
		inline constexpr const wchar_t* Client_Mouse = L"GameObject_Client_Mouse";
		inline constexpr const wchar_t* Scope = L"GameObject_Scope";
		inline constexpr const wchar_t* Inven = L"GameObject_Inven";
		inline constexpr const wchar_t* HUD = L"GameObject_HUD";
		inline constexpr const wchar_t* QuaterViewCam = L"GameObject_QuaterViewCam";
		inline constexpr const wchar_t* FreeCam = L"GameObject_FreeCam";
		inline constexpr const wchar_t* MapToolCam = L"GameObject_MapToolCam";
		inline constexpr const wchar_t* StaticProp = L"GameObject_StaticProp";
		inline constexpr const wchar_t* Tree_Instance = L"GameObject_Tree_Instance";
		inline constexpr const wchar_t* Weapon = L"GameObject_Weapon";
		inline constexpr const wchar_t* BaseTerrain1 = L"GameObject_BaseTerrain1";
		inline constexpr const wchar_t* LabTerrain1 = L"GameObject_LabTerrain1";
		inline constexpr const wchar_t* SandBag = L"GameObject_SandBag";
		inline constexpr const wchar_t* Wolf = L"GameObject_Wolf";
		inline constexpr const wchar_t* DeadBox = L"GameObject_DeadBox";
		inline constexpr const wchar_t* ItemBox_Manager = L"GameObject_ItemBox_Manager";
	}

	/* =========================================================
	*  레이어 태그
	* ========================================================= */
	namespace Layer
	{
		inline constexpr const wchar_t* BackGround = L"Layer_BackGround";
		inline constexpr const wchar_t* GameObject = L"Layer_GameObject";
	}

	/* =========================================================
	*  컴포넌트 슬롯 태그 (Com_Transform은 엔진의 g_strTransformComTag 사용)
	* ========================================================= */
	namespace Com
	{
		inline constexpr const wchar_t* Texture = L"Com_Texture";
		inline constexpr const wchar_t* Blend = L"Com_Blend";
		inline constexpr const wchar_t* Diffuse = L"Com_Diffuse";
		inline constexpr const wchar_t* IconTex = L"Com_IconTex";
		inline constexpr const wchar_t* Buffer = L"Com_Buffer";
		inline constexpr const wchar_t* VS = L"Com_VS";
		inline constexpr const wchar_t* PS = L"Com_PS";
		inline constexpr const wchar_t* PS_Shadow = L"Com_PS_SHADOW";
		inline constexpr const wchar_t* PS_Occluded = L"Com_PS_OCCLUDEDPLAYER";
	}
}