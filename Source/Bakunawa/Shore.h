// The sand bank along the coast (Godot space: metres, Y up, -Z = toward the sea). The land's top edge is the line
// z = 0, y = 0; the bank runs from there down under the water, so the land's vertical face is never seen.
#pragma once

#include "CoreMinimal.h"

namespace Shore
{
	/** Bank points from the top (the land's edge) through the first one under the water: they get collision. */
	constexpr int32 DryPoints = 6;

	/** How far the walkable sand lip reaches past the land's straight edge at X (negative z; 0 in front of docks). */
	float LipEdge(float X);

	/** Outline wobble along the coast: how far the bank reaches out at X, 0.8 .. 1.2. */
	float BankScale(float X);

	/** The bank's cross-section at X: (z, y) points from (0, 0) down to below the water, both strictly decreasing.
	 *  Point 1 ends the nearly flat lip (walkable); after it the bank is steeper than a kid can stand on. */
	void BankProfile(float X, TArray<FVector2D>& Out);

	/** z where the bank meets the calm sea (y = SEA_Y) at X. */
	float Waterline(float X);
}
