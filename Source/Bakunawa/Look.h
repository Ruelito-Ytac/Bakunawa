// Every pack asset and Tripo model the game loads by path, listed once. Tools/fab_assets.py reads the "/Game/..." strings in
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

	// wooden fences along the village's sides (ground blend pass; Lowpoly Handpainted Environment)
	inline constexpr const TCHAR* Fence = TEXT("/Game/HandPaintedEnvironment/Assets/Models/Fence.Fence");

	// a log to sit on (Lowpoly Handpainted Environment)
	inline constexpr const TCHAR* Log = TEXT("/Game/HandPaintedEnvironment/Assets/Models/Log.Log");

	// every plant (Dressing.h): FREE Stylized Forest Sample (StyleHex Studio) only - grass and flower clumps, bushes,
	// broadleaf and birch trees
	inline constexpr const TCHAR* SGrass1 = TEXT("/Game/StyleHex_Studio/Free_Packs/FREE_Stylized_Forest_Sample/Meshes/Foliage/SM_Fol_Grass_Clump_1.SM_Fol_Grass_Clump_1");
	inline constexpr const TCHAR* SGrass2 = TEXT("/Game/StyleHex_Studio/Free_Packs/FREE_Stylized_Forest_Sample/Meshes/Foliage/SM_Fol_Grass_Clump_2.SM_Fol_Grass_Clump_2");
	inline constexpr const TCHAR* SGrass3 = TEXT("/Game/StyleHex_Studio/Free_Packs/FREE_Stylized_Forest_Sample/Meshes/Foliage/SM_Fol_Grass_Clump_3.SM_Fol_Grass_Clump_3");
	inline constexpr const TCHAR* SGrass4 = TEXT("/Game/StyleHex_Studio/Free_Packs/FREE_Stylized_Forest_Sample/Meshes/Foliage/SM_Fol_Grass_Clump_4.SM_Fol_Grass_Clump_4");
	inline constexpr const TCHAR* SGrass5 = TEXT("/Game/StyleHex_Studio/Free_Packs/FREE_Stylized_Forest_Sample/Meshes/Foliage/SM_Fol_Grass_Clump_5.SM_Fol_Grass_Clump_5");
	inline constexpr const TCHAR* SFlower1 = TEXT("/Game/StyleHex_Studio/Free_Packs/FREE_Stylized_Forest_Sample/Meshes/Foliage/SM_Fol_Flower_Clump_1.SM_Fol_Flower_Clump_1");
	inline constexpr const TCHAR* SFlower2 = TEXT("/Game/StyleHex_Studio/Free_Packs/FREE_Stylized_Forest_Sample/Meshes/Foliage/SM_Fol_Flower_Clump_2.SM_Fol_Flower_Clump_2");
	inline constexpr const TCHAR* SFlower3 = TEXT("/Game/StyleHex_Studio/Free_Packs/FREE_Stylized_Forest_Sample/Meshes/Foliage/SM_Fol_Flower_Clump_3.SM_Fol_Flower_Clump_3");
	inline constexpr const TCHAR* Bush1 = TEXT("/Game/StyleHex_Studio/Free_Packs/FREE_Stylized_Forest_Sample/Meshes/Foliage/SM_Fol_Bush_1.SM_Fol_Bush_1");
	inline constexpr const TCHAR* Bush2 = TEXT("/Game/StyleHex_Studio/Free_Packs/FREE_Stylized_Forest_Sample/Meshes/Foliage/SM_Fol_Bush_2.SM_Fol_Bush_2");
	inline constexpr const TCHAR* Broadleaf1 = TEXT("/Game/StyleHex_Studio/Free_Packs/FREE_Stylized_Forest_Sample/Meshes/Trees/SM_Tree_Broadleaf_1.SM_Tree_Broadleaf_1");
	inline constexpr const TCHAR* Broadleaf2 = TEXT("/Game/StyleHex_Studio/Free_Packs/FREE_Stylized_Forest_Sample/Meshes/Trees/SM_Tree_Broadleaf_2.SM_Tree_Broadleaf_2");
	inline constexpr const TCHAR* Birch1 = TEXT("/Game/StyleHex_Studio/Free_Packs/FREE_Stylized_Forest_Sample/Meshes/Trees/SM_Tree_Birch_1.SM_Tree_Birch_1");
	inline constexpr const TCHAR* Birch2 = TEXT("/Game/StyleHex_Studio/Free_Packs/FREE_Stylized_Forest_Sample/Meshes/Trees/SM_Tree_Birch_2.SM_Tree_Birch_2");
	// the pebble shore (Shore::Pebbles, look pass 4): StyleHex stones, in Shore::PEBBLE_KINDS order
	inline constexpr const TCHAR* Stone1 = TEXT("/Game/StyleHex_Studio/Free_Packs/FREE_Stylized_Forest_Sample/Meshes/Stones/SM_Stone_1.SM_Stone_1");
	inline constexpr const TCHAR* Stone2 = TEXT("/Game/StyleHex_Studio/Free_Packs/FREE_Stylized_Forest_Sample/Meshes/Stones/SM_Stone_2.SM_Stone_2");
	inline constexpr const TCHAR* Stone3 = TEXT("/Game/StyleHex_Studio/Free_Packs/FREE_Stylized_Forest_Sample/Meshes/Stones/SM_Stone_3.SM_Stone_3");
	inline constexpr const TCHAR* Boulder = TEXT("/Game/StyleHex_Studio/Free_Packs/FREE_Stylized_Forest_Sample/Meshes/Stones/SM_Stone_Boulder_1.SM_Stone_Boulder_1");

	// FANTASTIC - Village Pack (Tidal Flask Studios): paddles and fishing-village props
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
	// ...without its Norse runes (Sparks2) and its spell spiral (Spiral1): a tail hitting the sand, not a spell
	inline constexpr const TCHAR* FxShockwaveOff[] = { TEXT("Sparks2"), TEXT("Spiral1") };
	inline constexpr const TCHAR* FxLevelUp = TEXT("/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_LevelUp.NS_Free_Spells_LevelUp");
	// the night village (2026-12-15): drum waves fly to the Bakunawa and burst on its head; healing on the hurt
	inline constexpr const TCHAR* FxNotes = TEXT("/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Aura_Notes.NS_Free_Spells_Aura_Notes");
	inline constexpr const TCHAR* FxBellWave = TEXT("/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Aura_Lightning.NS_Free_Spells_Aura_Lightning");
	inline constexpr const TCHAR* FxImpact = TEXT("/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Explosion.NS_Free_Spells_Explosion");
	inline constexpr const TCHAR* FxHealAura = TEXT("/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Aura_Healing.NS_Free_Spells_Aura_Healing");
	inline constexpr const TCHAR* FxHealBuff = TEXT("/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Buff_Healing.NS_Free_Spells_Buff_Healing");
	/** Candidates shown by -fxgallery (the ones not picked are never loaded by the game). */
	inline constexpr const TCHAR* FxCandidates[] = {
		TEXT("/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Aura_Notes.NS_Free_Spells_Aura_Notes"),
		TEXT("/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Buff_Notes.NS_Free_Spells_Buff_Notes"),
		TEXT("/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Aura_Lightning.NS_Free_Spells_Aura_Lightning"),
		TEXT("/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Aura_Fire.NS_Free_Spells_Aura_Fire"),
		TEXT("/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Aura_Mana.NS_Free_Spells_Aura_Mana"),
		TEXT("/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Buff_Lightning.NS_Free_Spells_Buff_Lightning"),
		TEXT("/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Circle.NS_Free_Spells_Circle"),
		TEXT("/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Explosion.NS_Free_Spells_Explosion"),
		TEXT("/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Aura_Healing.NS_Free_Spells_Aura_Healing"),
		TEXT("/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Buff_Healing.NS_Free_Spells_Buff_Healing") };

	// every kid's pot and spoon (FANTASTIC - Village Pack)
	inline constexpr const TCHAR* KidPot = TEXT("/Game/Fantastic_Village_Pack/meshes/props/food/SM_PROP_cookingpot_small.SM_PROP_cookingpot_small");
	inline constexpr const TCHAR* KidSpoon = TEXT("/Game/Fantastic_Village_Pack/meshes/props/deco/SM_PROP_spoon_01.SM_PROP_spoon_01");

	// docks (FANTASTIC - Village Pack): rope-railed bridge pieces for the walkway, a plank deck for the platform,
	// wooden posts as pilings and banded posts as mooring posts
	inline constexpr const TCHAR* DockBridge = TEXT("/Game/Fantastic_Village_Pack/meshes/props/construction/SM_PROP_bridge_wood_01.SM_PROP_bridge_wood_01");
	inline constexpr const TCHAR* DockDeck = TEXT("/Game/Fantastic_Village_Pack/meshes/props/construction/SM_PROP_walkway_wood.SM_PROP_walkway_wood");
	inline constexpr const TCHAR* DockPiling = TEXT("/Game/Fantastic_Village_Pack/meshes/props/construction/SM_PROP_wall_wood_post_03.SM_PROP_wall_wood_post_03");
	inline constexpr const TCHAR* DockMooring = TEXT("/Game/Fantastic_Village_Pack/meshes/props/construction/SM_PROP_wall_wood_post_01.SM_PROP_wall_wood_post_01");

	// the door lanterns (Lowpoly Handpainted Environment)
	inline constexpr const TCHAR* Lamppost = TEXT("/Game/HandPaintedEnvironment/Assets/Models/Lamppost.Lamppost");

	// the user's Tripo models (Tripo/*.fbx, imported by Tools/make_assets.py step "tripo"; docs/tripo-assets.md). Each
	// is 1 m on its longest side with its base at the origin; the game scales them. Bahay kubo: HouseKit.h fits them
	inline constexpr const TCHAR* KuboA = TEXT("/Game/Bakunawa/Models/SM_BahayKubo_A.SM_BahayKubo_A");
	inline constexpr const TCHAR* KuboB = TEXT("/Game/Bakunawa/Models/SM_BahayKubo_B.SM_BahayKubo_B");
	inline constexpr const TCHAR* KuboC = TEXT("/Game/Bakunawa/Models/SM_BahayKubo_C.SM_BahayKubo_C");
	inline constexpr const TCHAR* KuboD = TEXT("/Game/Bakunawa/Models/SM_BahayKubo_D.SM_BahayKubo_D");
	inline constexpr const TCHAR* Drum = TEXT("/Game/Bakunawa/Models/SM_Drum.SM_Drum");
	inline constexpr const TCHAR* Bell = TEXT("/Game/Bakunawa/Models/SM_Bell.SM_Bell");
	inline constexpr const TCHAR* BellFrame = TEXT("/Game/Bakunawa/Models/SM_BellFrame.SM_BellFrame");
	inline constexpr const TCHAR* Bangka = TEXT("/Game/Bakunawa/Models/SM_Bangka.SM_Bangka");
	inline constexpr const TCHAR* PalmA = TEXT("/Game/Bakunawa/Models/SM_CoconutPalm_A.SM_CoconutPalm_A");
	inline constexpr const TCHAR* PalmB = TEXT("/Game/Bakunawa/Models/SM_CoconutPalm_B.SM_CoconutPalm_B");
	inline constexpr const TCHAR* Banana = TEXT("/Game/Bakunawa/Models/SM_BananaPlant.SM_BananaPlant");
	// the Bakunawa: the Tripo serpent re-rigged by Tools/serpent_rig.py (make_assets step "serpent"), posed by Serpent.cpp
	inline constexpr const TCHAR* SerpentMesh = TEXT("/Game/Bakunawa/Serpent/SKM_Bakunawa.SKM_Bakunawa");
	inline constexpr const TCHAR* SerpentMat = TEXT("/Game/Bakunawa/Serpent/MI_Bakunawa.MI_Bakunawa");

	// where and how big the Tripo story props stand (Godot metres; each mesh is 1 m tall, base at its pivot)
	inline const FVector DRUM_POS(0.0, 0.0, 9.5);
	inline constexpr float DRUM_TALL = 1.12f;        // Lolo's palms (KidAnim drum hold) come down at ~1.1 m
	inline constexpr float LOLO_FROM_DRUM = 0.55f;   // drum centre to Lolo, toward the village (+z)
	inline constexpr float BELL_FRAME_TALL = 3.4f;   // 3.25 m wide
	inline constexpr float BELL_HOOK_Y = 2.9f;       // under the frame's crossbeam
	inline constexpr float BELL_TALL = 1.25f;        // hook to rim

	// the torches' flame (Free Fire VFX, Vefects): its small fire, sat in the cup at the pole's top
	inline constexpr float TORCH_FIRE_Y = 2.2f;
	inline constexpr float TORCH_FIRE_SCALE = 0.4f;
	inline constexpr const TCHAR* FxTorch = TEXT("/Game/Vefects/Free_Fire/Shared/Particles/NS_Fire_Small.NS_Fire_Small");

	inline constexpr const TCHAR* All[] = { KuboA, KuboB, KuboC, KuboD, Drum, Bell, BellFrame, Bangka, PalmA, PalmB, Banana, SerpentMesh, SerpentMat, FxTorch, Lamppost,
		DockBridge, DockDeck, DockPiling, DockMooring, KidPot, KidSpoon, FxShockwave, FxLevelUp, FxNotes, FxBellWave, FxImpact, FxHealAura, FxHealBuff, Rock1, Rock2, Rock3, Rock4,
		Log, SGrass1, SGrass2, SGrass3, SGrass4, SGrass5, SFlower1, SFlower2, SFlower3, Bush1, Bush2, Broadleaf1, Broadleaf2,
		Birch1, Birch2, Stone1, Stone2, Stone3, Boulder, Paddle, Basket1, Basket2, Basket3, Bucket, Crate, Barrel, Fish, Sack, Coconut, BigPot,
		Firepit, Woodpile };

	/** Debug lookups by name (-meshgallery=KuboA,...). */
	struct FNamed { const TCHAR* Name; const TCHAR* Path; };
	inline constexpr FNamed Named[] = { { TEXT("KuboA"), KuboA }, { TEXT("KuboB"), KuboB }, { TEXT("KuboC"), KuboC },
		{ TEXT("KuboD"), KuboD }, { TEXT("Drum"), Drum }, { TEXT("Bell"), Bell }, { TEXT("BellFrame"), BellFrame },
		{ TEXT("Bangka"), Bangka }, { TEXT("PalmA"), PalmA }, { TEXT("PalmB"), PalmB }, { TEXT("Banana"), Banana },
		{ TEXT("Lamppost"), Lamppost } };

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
