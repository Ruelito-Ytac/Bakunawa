// The painted ground's layout as a function, shared by the dressing (where plants grow) and the ground material
// (Tools/make_assets.py GROUND_MASKS has the HLSL twin: same expression, same constants).
// Godot space (metres, Y up, -Z = sea).
#pragma once

#include "CoreMinimal.h"

namespace Ground
{
	/** 0..1, >= 0.5 is painted green: the land behind the village (z > ~32), the sides (|x| > ~39) and patches
	 *  between the houses. The beach's sand paints over it up to SAND_MAX_Z. */
	float GrassField(float X, float Z);

	/** GrassField with the footpaths cut out (Paths::Field): where grass grows and plants stand. */
	float GrassAt(float X, float Z);

	/** The painted sand reaches no farther inland than this (SandTo 7.6 + its 2 m wobble + 0.7 blend). */
	constexpr float SAND_MAX_Z = 10.5f;
}
