// The sand bank along the coast (Godot space: metres, Y up, -Z = toward the sea). The land's top edge is the line
// z = 0, y = 0; the bank runs from there down under the water, so the land's vertical face is never seen.
#pragma once

#include "CoreMinimal.h"

class UPrimitiveComponent;

namespace Shore
{
	/** Bank points from the top (the land's edge) through the first one under the water: they get collision. */
	constexpr int32 DryPoints = 9;

	/** Look pass 5: the bank is a rounded arc. Kids can walk on its gentle top; from this depth (metres below the land)
	 *  down it is too steep to stand on, so a kid who goes further slides into the sea. */
	constexpr float SLIDE_BELOW = 0.6f;

	/** How far the walkable sand lip reaches past the land's straight edge at X (negative z; 0 in front of docks). */
	float LipEdge(float X);

	/** Outline wobble along the coast: how far the bank reaches out at X, 0.8 .. 1.2. */
	float BankScale(float X);

	/** The bank's cross-section at X: (z, y) points from (0, 0) down to below the water, both strictly decreasing.
	 *  Point 1 ends the nearly flat lip; after it the bank curves down, steeper with every point (SLIDE_BELOW). */
	void BankProfile(float X, TArray<FVector2D>& Out);

	/** z where the bank meets the calm sea (y = SEA_Y) at X. */
	float Waterline(float X);

	/** Height of the ground at (X, Z): the land's top inland, the bank's surface past the edge. */
	float BankHeight(float X, float Z);

	/** Collision for the bank's solid part: blocks kids and the follow camera; the lip walkable, the slope not. */
	void SetupBankCollision(UPrimitiveComponent* C);

	/** Where a kid who reaches the water at P (feet, Godot) starts swimming: clear of the bank's solid part. */
	FVector SwimEntry(const FVector& P);

	struct FRock
	{
		int32 Kind = 0;                        // index into the shore rock meshes
		FVector PosG = FVector::ZeroVector;    // the rock's base (centre of its bottom), Godot metres
		float YawDeg = 0.0f;
		float SizeM = 1.0f;                    // width
	};

	/** Rock clusters on the bank near the waterline (Kinds 0 .. NumKinds-1); none in front of a dock. */
	TArray<FRock> Rocks(int32 NumKinds);

	/** Look pass 4: StyleHex pebbles and stones along the waterline and in the clear shallows (the reference picture's
	 *  pebble shore). Kind indexes PEBBLE_KINDS = { Stone1, Stone2, Stone3, Boulder }; boulders only flank the village. */
	struct FPebble
	{
		int32 Kind = 0;
		FVector PosG = FVector::ZeroVector;    // centre of the stone's bottom, Godot metres (half sunk into the bank)
		float YawDeg = 0.0f;
		float Size = 0.3f;                     // width, metres
	};
	constexpr int32 PEBBLE_KINDS = 4;

	/** Fixed layout (same every run): x -150 .. 150, waterline -3 m .. +1.5 m, clear of the docks and climb-out spots. */
	TArray<FPebble> Pebbles();
}
