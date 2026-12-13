// Shore and dock geometry helpers (main.gd climb_point, kid.gd _dock_of / _waypoint). Godot space.
#pragma once

#include "CoreMinimal.h"

namespace VillageGeo
{
	/** Nearest dry spot (land edge or a dock) for someone in the water. */
	FVector ClimbPoint(const FVector& P);

	/** X of the dock closest to X. */
	float DockOf(float X);

	/** Next point to walk to from From towards Target, routing along the narrow dock walkways. */
	FVector Waypoint(const FVector& From, const FVector& Target);

	/** The visible plank walkway of the dock at X: centre and size (Godot metres, top at y=0). */
	void DockWalkway(float X, FVector& OutCentre, FVector& OutSize);
}
