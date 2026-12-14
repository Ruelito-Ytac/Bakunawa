// The village's footpaths (ground blend pass, 2026-12-14): a winding street between the two rows of houses, lanes
// down to the beach between the front houses, a branch to every back door, a doorstep at every front door and a
// stone plaza round Lolo's drum. Pure layout (no engine objects) so it can be tested: ABakunawaGame bakes Field into
// the ground material's path mask and lays Stones as sunk flagstones (Lowpoly Handpainted Environment tiles).
// Godot space (metres, Y up, -Z = sea).
#pragma once

#include "CoreMinimal.h"

namespace Paths
{
	/** A stretch of path: from A to B (ground plane: X = Godot x, Y = Godot z), HalfW metres either side of the
	 *  line. A == B is a round plaza of radius HalfW. */
	struct FSeg
	{
		FVector2D A, B;
		float HalfW = 0.8f;
	};
	const TArray<FSeg>& Segments();

	/** Soft edge of the path's trodden earth beyond HalfW, metres. */
	constexpr float FADE = 0.6f;
	/** 0..1: 1 on a path, fading to 0 at HalfW + FADE. Grass never grows where this is high. */
	float Field(float X, float Z);

	/** One flagstone: Kind 0..3 is Dressing::Flag1..Flag4 (flattened stones), Scale on TILE_M, sunk to show SHOW. */
	struct FStone
	{
		FVector PosG = FVector::ZeroVector;
		float YawDeg = 0.0f;   // Unreal yaw
		float Scale = 0.5f;
		int32 Kind = 0;
	};
	constexpr float TILE_M = 1.25f;      // a flagstone's width at scale 1 (Dressing's Flag kinds: SizeM)
	constexpr float TILE_THICK = 0.3f;   // its thickness at scale 1 (Flag kinds: HeightM)
	constexpr float SHOW = 0.06f;        // how far a stone's domed top stands out of the ground
	/** Fixed-seed flagstones along every path: none in a house, on the drum, by a torch pole or out on the sand,
	 *  and no two overlapping. */
	TArray<FStone> Stones();

	/** The path mask texture covers this rectangle (Godot x, z), PX_PER_M texels a metre. */
	constexpr float MASK_X0 = -48.0f, MASK_Z0 = 4.0f, MASK_W = 96.0f, MASK_H = 36.0f;
	constexpr int32 PX_PER_M = 8;
}
