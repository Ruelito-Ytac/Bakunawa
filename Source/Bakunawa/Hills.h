// Low rolling hills far behind and beside the village (Godot space: metres, Y up, -Z = sea), for depth: the fog turns
// them into soft blue-grey shapes like the hills in the user's reference. Pure height function + its mesh is built in
// BakunawaGame_World.cpp (BuildHills). Inside the village and the bay they stay far under the land and the seabed.
#pragma once

#include "CoreMinimal.h"

namespace Hills
{
	/** The grid the mesh covers: x in [-X_HALF, X_HALF], z in [Z_MIN, Z_MAX], STEP metres apart. */
	constexpr float X_HALF = 450.0f;
	constexpr float Z_MIN = -350.0f;   // far enough out to sea that the headlands have sunk under it
	constexpr float Z_MAX = 460.0f;
	constexpr float STEP = 5.0f;
	/** Under the land (top 0) and the seabed (-4): where the hills are "not there". */
	constexpr float FLOOR_Y = -30.0f;

	/** How far (m) a point is into the hills: behind z = 105, or beyond |x| = 160 on land; out at sea the side hills
	 *  sink (headlands sloping into the water). <= 0 = the village / bay / open sea. */
	float Depth(float X, float Z);

	/** Ground height of the hills at (X, Z): FLOOR_Y where Depth <= 0, rising to roughly 20..75 m far out. */
	float Height(float X, float Z);
}
