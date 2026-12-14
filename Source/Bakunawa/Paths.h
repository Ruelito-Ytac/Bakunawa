// The village's footpaths (ground blend pass, 2026-12-14; look pass 5 paved the main ones): a paved street winding
// between the two rows of houses, a paved walk along the front row and a paved plaza round Lolo's drum (fitted stones,
// the user's reference picture), dirt lanes down to the walk between the front houses and a dirt step from every door
// not on a path. Pure layout (no engine objects) so it can be tested: ABakunawaGame bakes Dist and PavedDist into the
// ground material's path mask (red, green). Godot space (metres, Y up, -Z = sea).
#pragma once

#include "CoreMinimal.h"

namespace Paths
{
	/** A stretch of path: from A to B (ground plane: X = Godot x, Y = Godot z), HalfW metres either side of the
	 *  line. A == B is a round plaza of radius HalfW. Stretches with the same Path id are one path (a chain). */
	struct FSeg
	{
		FVector2D A, B;
		float HalfW = 0.8f;
		bool bPaved = false;   // fitted stones (the street, the walk, the plaza); else trodden dirt
		int32 Path = 0;
	};
	const TArray<FSeg>& Segments();

	/** Where two different paths meet, their edges blend (a smooth union this many metres wide): the corners are worn
	 *  round, as walkers cut them (ground grill, 2026-12-14: the user's circled junctions). */
	constexpr float JOIN = 2.6f;
	/** The smooth union of two signed distances (a polynomial smooth minimum over JOIN metres). */
	float Join(float A, float B);
	/** The plaza is not a drawn circle: its radius wanders up to this much. */
	constexpr float PLAZA_WOBBLE = 0.26f;

	/** Signed distance in metres from the edge of the nearest path (any kind): negative on a path. The edges wander
	 *  a little (dirt more than paving) and different paths join in rounded corners (JOIN). */
	float Dist(float X, float Z);
	/** The same over the paved paths alone (the street, the walk, the plaza). Dist <= PavedDist everywhere. */
	float PavedDist(float X, float Z);

	/** Grass takes over this far outside a path's edge (M_VillageGround's soil margin lies between). */
	constexpr float GRASS_EDGE = 0.2f;
	/** Field fades from 1 at a path's edge to 0 at 2 * GRASS_EDGE, so 0.5 is where the grass begins. */
	constexpr float FADE = 2.0f * GRASS_EDGE;
	/** A paved path's edge: the stones stop in a line (the material breaks it up stone by stone). */
	constexpr float PAVED_FADE = 0.3f;
	/** 0..1: 1 on any path, fading to 0 at FADE beyond its edge. Grass never grows where this is high. */
	float Field(float X, float Z);
	/** Field of the paved paths alone: where the ground shows fitted stones. */
	float PavedField(float X, float Z);

	/** The path mask texture covers this rectangle (Godot x, z), PX_PER_M texels a metre. It stores Dist (red) and
	 *  PavedDist (green) as 0.5 + d / (2 * MASK_RANGE), clamped. */
	constexpr float MASK_X0 = -48.0f, MASK_Z0 = 4.0f, MASK_W = 96.0f, MASK_H = 36.0f;
	constexpr int32 PX_PER_M = 8;
	constexpr float MASK_RANGE = 2.0f;
}
