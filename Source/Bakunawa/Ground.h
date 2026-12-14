// The painted ground's layout as a function, shared by the dressing (where plants grow) and the ground material
// (Tools/make_assets.py GROUND_MASKS has the HLSL twin: same expression, same constants).
// Godot space (metres, Y up, -Z = sea).
#pragma once

#include "CoreMinimal.h"

namespace Ground
{
	/** Where the painted beach ends inland (M_VillageGround's SandTo), before its wobble along the coast. */
	constexpr float SAND_TO = 7.6f;
	/** The wobble's reach either way (SandEdge), and the sand's soft edge beyond it. */
	constexpr float SAND_WOBBLE = 1.9f, SAND_BLEND = 0.7f;

	/** z where the painted sand gives way to the land at X: SAND_TO and a slow wobble along the coast. (The material
	 *  adds +-0.3 m of texture noise on top.) */
	float SandEdge(float X);

	/** 0..1: 1 on the beach's sand, 0 inland past SandEdge + SAND_BLEND. */
	float SandAt(float X, float Z);

	/** 0..1, >= 0.5 is painted green. Look pass 5: the whole land is grass (the user's reference: a green village
	 *  with paths through it); only the beach's sand covers it. */
	float GrassField(float X, float Z);

	/** GrassField with the footpaths cut out (Paths::Field): where grass grows and plants stand. */
	float GrassAt(float X, float Z);

	/** The painted sand reaches no farther inland than this, and covers everything seaward of SAND_MIN_Z. */
	constexpr float SAND_MAX_Z = SAND_TO + SAND_WOBBLE + SAND_BLEND + 0.3f;
	constexpr float SAND_MIN_Z = SAND_TO - SAND_WOBBLE - SAND_BLEND - 0.3f;
}
