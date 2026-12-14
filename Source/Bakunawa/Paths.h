// The village's footpaths (ground blend pass, 2026-12-14; look pass 5 paved the main ones): a paved street winding
// between the two rows of houses, a paved walk along the front row and a paved plaza round Lolo's drum (fitted stones,
// the user's reference picture), dirt lanes down to the walk between the front houses and a dirt step from every door
// not on a path. Pure layout (no engine objects) so it can be tested: ABakunawaGame bakes Field and PavedField into the
// ground material's path mask (red, green). Godot space (metres, Y up, -Z = sea).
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
		bool bPaved = false;   // fitted stones (the street, the walk, the plaza); else trodden dirt
	};
	const TArray<FSeg>& Segments();

	/** Soft edge of a dirt path's trodden earth beyond HalfW, metres (it wanders a little too). */
	constexpr float FADE = 0.6f;
	/** A paved path's edge: the stones stop in a line (the material breaks it up stone by stone). */
	constexpr float PAVED_FADE = 0.3f;
	/** 0..1: 1 on any path, fading to 0 at HalfW + its fade. Grass never grows where this is high. */
	float Field(float X, float Z);
	/** Field of the paved paths alone: where the ground shows fitted stones. */
	float PavedField(float X, float Z);

	/** The path mask texture covers this rectangle (Godot x, z), PX_PER_M texels a metre. */
	constexpr float MASK_X0 = -48.0f, MASK_Z0 = 4.0f, MASK_W = 96.0f, MASK_H = 36.0f;
	constexpr int32 PX_PER_M = 8;
}
