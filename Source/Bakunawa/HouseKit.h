// The village houses from the Lowpoly Handpainted Environment pack: which model stands on which of the 12 house
// spots, turned so its door faces the sea, scaled and measured (footprint, door, height) for gameplay.
// Godot space (metres, Y up, -Z = sea), like Tune.h.
#pragma once

#include "CoreMinimal.h"

namespace HouseKit
{
	enum EModel : int32 { Small, Baker, Large, Tavern, Witch, Count };

	struct FModel
	{
		const TCHAR* Path;     // a Look.h path
		float YawDeg;          // Unreal yaw so the door faces the sea (multiples of 90 only: footprints stay axis-aligned)
		float Scale;
		FVector2D Half;        // footprint half size after yaw+scale: X = Godot x, Y = Godot z (metres)
		float DoorX;           // door offset from the centre along Godot x, |DoorX| <= 1.5
		float Height;          // metres after scale (roof top)
		FVector LanternG;      // lantern post offset from the house centre (Godot)
		FVector PivotG;        // mesh pivot offset from the footprint centre (Godot): where the mesh goes
	};
	const FModel& Model(int32 M);

	struct FPlaced
	{
		int32 Model = 0;
		FVector Centre = FVector::ZeroVector;   // footprint centre on the ground
		FVector Door = FVector::ZeroVector;     // where a kid stands to bang at the door
		FVector2D Half = FVector2D::ZeroVector;
	};
	/** Spot = index into Tune::HOUSE_SPOTS; the front wall sits at spot.z - 1.8, Door = (centre.x + DoorX, 0, spot.z - 3.0). */
	FPlaced Place(int32 Spot);
	/** Inside any placed house's footprint grown by Margin (ground plane, Y ignored). */
	bool InFootprint(const FVector& P, float Margin);
}
