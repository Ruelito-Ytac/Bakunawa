// Set dressing from the Fab packs: grass, plants, trees, boats and fishing-village props. Pure layout (no engine
// objects) so it can be tested; ABakunawaGame::BuildDressing turns it into one instanced mesh per kind, no collision.
// Positions are Godot space (metres, Y up, -Z = sea). Nothing may sit on a gameplay read (IsClear).
#pragma once

#include "CoreMinimal.h"

namespace Dressing
{
	/** Where the follow camera can be: the play area (x +-42.5, z <= 36.5) plus its 7.5 m arm (Kid.cpp). */
	constexpr float CAMERA_SIDE_X = 42.5f + 7.5f;
	constexpr float CAMERA_BACK_Z = 36.5f + 7.5f;

	enum EKind : int32
	{
		SGrass1, SGrass2, SGrass3, SGrass4, SGrass5, SFlower1, SFlower2, SFlower3,   // the carpet (IsCarpet)
		Bush1, Bush2, Broadleaf1, Broadleaf2, Birch1, Birch2,                         // plants end here (IsPlant)
		Rowboat, Paddle, Basket1, Basket2, Basket3, Fish, Bucket, Crate, Barrel, Sack, BigPot, Firepit, Woodpile, Log, Coconut,
		// ground blend pass: the paths' flagstones (Paths::Stones, not in Layout), stones by the paths and on the grass
		// edges, the fences along the village's sides
		Flag1, Flag2, Flag3, Flag4, Pebble1, Pebble2, Rock1, Rock3, Fence,
		Count
	};

	struct FKindInfo
	{
		const TCHAR* Path = nullptr;   // a Look.h path
		float SizeM = 1.0f;            // target size: height if bByHeight, else the longest horizontal side
		bool bByHeight = true;
		float Radius = 0.3f;           // keep-out radius at Scale 1 (metres)
		bool bShadow = true;
		bool bDense = false;           // the carpet: hierarchical instances, no shadow, culled at 45-65 m, sits on its pivot
		float HeightM = 0.0f;          // > 0: squashed to this height at Scale 1 (the paths' flagstones are flattened stones)
	};

	struct FDressItem
	{
		int32 Kind = 0;
		FVector PosG = FVector::ZeroVector;   // bottom centre; Y = 0 on the ground
		float YawDeg = 0.0f;
		float Scale = 1.0f;                   // multiplier on the kind's SizeM
		/** Leaf colour for trees (look pass 4, the reference's colourful trees): 0 natural green, else TINT_RED,
		 *  TINT_PINK or TINT_GOLD. Always 0 for anything that is not a tree. */
		int32 Tint = 0;
	};
	constexpr int32 TINT_RED = 1, TINT_PINK = 2, TINT_GOLD = 3, TINT_COUNT = 4;

	const FKindInfo& Info(int32 Kind);
	/** Grass, flowers, bushes and trees (the rest are props). */
	bool IsPlant(int32 Kind);
	/** The low carpet: grass and flower clumps. */
	bool IsCarpet(int32 Kind);
	/** Broadleaf and birch trees. */
	bool IsTree(int32 Kind);

	/** Fixed-seed layout: the same village every run. */
	TArray<FDressItem> Layout();

	/** The two landmarks beyond the camera's reach (ABakunawaGame::BuildLandmarks): the windmill behind the village,
	 *  the woodmill past its east end. Nothing of the dressing grows within KeepR of PosG (the mesh pivot). */
	struct FLandmark
	{
		const TCHAR* Path = nullptr;   // a Look.h path
		FVector PosG = FVector::ZeroVector;
		float YawDeg = 0.0f;           // Unreal yaw
		float KeepR = 8.0f;
	};
	const TArray<FLandmark>& Landmarks();

	/** True when a thing of RadiusM at PosG covers no gameplay spot (door discs, houses, torches, bell, drum, docks,
	 *  the villagers' banging rows, the kids' start). */
	bool IsClear(const FVector& PosG, float RadiusM);
}
