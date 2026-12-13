// Every Fab pack asset the game loads by path, listed once. Tools/fab_assets.py reads the "/Game/..." strings in
// this file to make /Game/Bakunawa/PAL_Fab (a PrimaryAssetLabel that makes the cooker ship exactly these assets and
// their dependencies) and to set the material usage flags they need. Packs and licences: docs/third-party-assets.md.
#pragma once

#include "CoreMinimal.h"
#include "UObject/UObjectGlobals.h"

namespace Look
{
	// Lowpoly Handpainted Environment (Yevheniia Yaremko): rocks along the shore, grass, plants, trees, logs
	inline constexpr const TCHAR* Rock1 = TEXT("/Game/HandPaintedEnvironment/Assets/Models/Rock_1.Rock_1");
	inline constexpr const TCHAR* Rock2 = TEXT("/Game/HandPaintedEnvironment/Assets/Models/Rock_2.Rock_2");
	inline constexpr const TCHAR* Rock3 = TEXT("/Game/HandPaintedEnvironment/Assets/Models/Rock_3.Rock_3");
	inline constexpr const TCHAR* Rock4 = TEXT("/Game/HandPaintedEnvironment/Assets/Models/Rock_4.Rock_4");

	// set dressing (Dressing.h): grass, plants, trees
	inline constexpr const TCHAR* GrassA = TEXT("/Game/HandPaintedEnvironment/Assets/Landscape/Foliage/Grass_1.Grass_1");
	inline constexpr const TCHAR* GrassB = TEXT("/Game/HandPaintedEnvironment/Assets/Landscape/Foliage/Grass_3.Grass_3");
	inline constexpr const TCHAR* Fern = TEXT("/Game/HandPaintedEnvironment/Assets/Models/Fern.Fern");
	inline constexpr const TCHAR* Plant = TEXT("/Game/HandPaintedEnvironment/Assets/Models/Plant.Plant");
	inline constexpr const TCHAR* Flowers1 = TEXT("/Game/HandPaintedEnvironment/Assets/Models/Flowers_1.Flowers_1");
	inline constexpr const TCHAR* Flowers2 = TEXT("/Game/HandPaintedEnvironment/Assets/Models/Flowers_2.Flowers_2");
	inline constexpr const TCHAR* Tree1 = TEXT("/Game/HandPaintedEnvironment/Assets/Models/Tree_1.Tree_1");
	inline constexpr const TCHAR* Tree2 = TEXT("/Game/HandPaintedEnvironment/Assets/Models/Tree_2.Tree_2");
	inline constexpr const TCHAR* Tree4 = TEXT("/Game/HandPaintedEnvironment/Assets/Models/Tree_4.Tree_4");
	inline constexpr const TCHAR* Log = TEXT("/Game/HandPaintedEnvironment/Assets/Models/Log.Log");

	// FREE Stylized Forest Sample (StyleHex Studio): bushes, broadleaf trees
	inline constexpr const TCHAR* Bush1 = TEXT("/Game/StyleHex_Studio/Free_Packs/FREE_Stylized_Forest_Sample/Meshes/Foliage/SM_Fol_Bush_1.SM_Fol_Bush_1");
	inline constexpr const TCHAR* Bush2 = TEXT("/Game/StyleHex_Studio/Free_Packs/FREE_Stylized_Forest_Sample/Meshes/Foliage/SM_Fol_Bush_2.SM_Fol_Bush_2");
	inline constexpr const TCHAR* Broadleaf1 = TEXT("/Game/StyleHex_Studio/Free_Packs/FREE_Stylized_Forest_Sample/Meshes/Trees/SM_Tree_Broadleaf_1.SM_Tree_Broadleaf_1");
	inline constexpr const TCHAR* Broadleaf2 = TEXT("/Game/StyleHex_Studio/Free_Packs/FREE_Stylized_Forest_Sample/Meshes/Trees/SM_Tree_Broadleaf_2.SM_Tree_Broadleaf_2");

	// FANTASTIC - Village Pack (Tidal Flask Studios): tall grass, leafy plant, boats and fishing-village props
	inline constexpr const TCHAR* GrassTall = TEXT("/Game/Fantastic_Village_Pack/meshes/environment/SM_ENV_PLANT_grass_village.SM_ENV_PLANT_grass_village");
	inline constexpr const TCHAR* Leafy = TEXT("/Game/Fantastic_Village_Pack/meshes/environment/SM_ENV_PLANT_leaf_village.SM_ENV_PLANT_leaf_village");
	inline constexpr const TCHAR* Rowboat = TEXT("/Game/Fantastic_Village_Pack/meshes/props/vehicles/SM_PROP_rowboat.SM_PROP_rowboat");
	inline constexpr const TCHAR* Paddle = TEXT("/Game/Fantastic_Village_Pack/meshes/props/vehicles/SM_PROP_rowboat_paddle_01.SM_PROP_rowboat_paddle_01");
	inline constexpr const TCHAR* Basket1 = TEXT("/Game/Fantastic_Village_Pack/meshes/props/container/SM_PROP_basket_01.SM_PROP_basket_01");
	inline constexpr const TCHAR* Basket2 = TEXT("/Game/Fantastic_Village_Pack/meshes/props/container/SM_PROP_basket_02.SM_PROP_basket_02");
	inline constexpr const TCHAR* Basket3 = TEXT("/Game/Fantastic_Village_Pack/meshes/props/container/SM_PROP_basket_03.SM_PROP_basket_03");
	inline constexpr const TCHAR* Bucket = TEXT("/Game/Fantastic_Village_Pack/meshes/props/container/SM_PROP_bucket_01.SM_PROP_bucket_01");
	inline constexpr const TCHAR* Crate = TEXT("/Game/Fantastic_Village_Pack/meshes/props/container/SM_PROP_crate_01.SM_PROP_crate_01");
	inline constexpr const TCHAR* Barrel = TEXT("/Game/Fantastic_Village_Pack/meshes/props/container/SM_PROP_barrel_01.SM_PROP_barrel_01");
	inline constexpr const TCHAR* Fish = TEXT("/Game/Fantastic_Village_Pack/meshes/props/food/SM_PROP_food_fish_01.SM_PROP_food_fish_01");
	inline constexpr const TCHAR* Sack = TEXT("/Game/Fantastic_Village_Pack/meshes/props/food/SM_PROP_sack_01.SM_PROP_sack_01");
	inline constexpr const TCHAR* Coconut = TEXT("/Game/Fantastic_Village_Pack/meshes/props/food/SM_PROP_food_coconut_01.SM_PROP_food_coconut_01");
	inline constexpr const TCHAR* BigPot = TEXT("/Game/Fantastic_Village_Pack/meshes/props/food/SM_PROP_cookingpot_big.SM_PROP_cookingpot_big");
	inline constexpr const TCHAR* Firepit = TEXT("/Game/Fantastic_Village_Pack/meshes/props/deco/SM_PROP_firepit.SM_PROP_firepit");
	inline constexpr const TCHAR* Woodpile = TEXT("/Game/Fantastic_Village_Pack/meshes/props/deco/SM_PROP_firepit_woodpile.SM_PROP_firepit_woodpile");

	// [18] Free Spells Niagara (UrtanoVFX): tail-slam shockwave, a burst when a house wakes and at a won CALL
	inline constexpr const TCHAR* FxShockwave = TEXT("/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Shockwave.NS_Free_Spells_Shockwave");
	inline constexpr const TCHAR* FxLevelUp = TEXT("/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_LevelUp.NS_Free_Spells_LevelUp");

	// every kid's pot and spoon (FANTASTIC - Village Pack)
	inline constexpr const TCHAR* KidPot = TEXT("/Game/Fantastic_Village_Pack/meshes/props/food/SM_PROP_cookingpot_small.SM_PROP_cookingpot_small");
	inline constexpr const TCHAR* KidSpoon = TEXT("/Game/Fantastic_Village_Pack/meshes/props/deco/SM_PROP_spoon_01.SM_PROP_spoon_01");

	// docks (FANTASTIC - Village Pack): rope-railed bridge pieces for the walkway, a plank deck for the platform,
	// wooden posts as pilings and banded posts as mooring posts
	inline constexpr const TCHAR* DockBridge = TEXT("/Game/Fantastic_Village_Pack/meshes/props/construction/SM_PROP_bridge_wood_01.SM_PROP_bridge_wood_01");
	inline constexpr const TCHAR* DockDeck = TEXT("/Game/Fantastic_Village_Pack/meshes/props/construction/SM_PROP_walkway_wood.SM_PROP_walkway_wood");
	inline constexpr const TCHAR* DockPiling = TEXT("/Game/Fantastic_Village_Pack/meshes/props/construction/SM_PROP_wall_wood_post_03.SM_PROP_wall_wood_post_03");
	inline constexpr const TCHAR* DockMooring = TEXT("/Game/Fantastic_Village_Pack/meshes/props/construction/SM_PROP_wall_wood_post_01.SM_PROP_wall_wood_post_01");

	inline constexpr const TCHAR* All[] = { DockBridge, DockDeck, DockPiling, DockMooring, KidPot, KidSpoon, FxShockwave, FxLevelUp, Rock1, Rock2, Rock3, Rock4,
		GrassA, GrassB, Fern, Plant, Flowers1, Flowers2, Tree1, Tree2, Tree4, Log, Bush1, Bush2, Broadleaf1, Broadleaf2,
		GrassTall, Leafy, Rowboat, Paddle, Basket1, Basket2, Basket3, Bucket, Crate, Barrel, Fish, Sack, Coconut, BigPot,
		Firepit, Woodpile };

	/** Loads once and keeps it for the whole run; logs a missing asset once and returns null. */
	template <class T>
	T* Get(const TCHAR* Path)
	{
		static TMap<FString, TObjectPtr<UObject>> Cache;
		if (const TObjectPtr<UObject>* Hit = Cache.Find(Path))
		{
			return Cast<T>(Hit->Get());
		}
		UObject* O = LoadObject<T>(nullptr, Path);
		if (O)
		{
			O->AddToRoot();
		}
		else
		{
			UE_LOG(LogTemp, Error, TEXT("Look: missing %s"), Path);
		}
		Cache.Add(Path, O);
		return Cast<T>(O);
	}
}
