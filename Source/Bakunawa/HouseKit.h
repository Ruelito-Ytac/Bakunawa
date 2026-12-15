// The village houses, the user's four Tripo bahay kubo: which model stands on which of the 12 house spots, turned so
// its ladder faces the sea, scaled and measured (footprint, door = the ladder's foot, height) for gameplay.
// Godot space (metres, Y up, -Z = sea), like Tune.h.
#pragma once

#include "CoreMinimal.h"

namespace HouseKit
{
	enum EModel : int32 { KuboA, KuboB, KuboC, KuboD, Count };

	struct FModel
	{
		const TCHAR* Path;     // a Look.h path
		float YawDeg;          // Unreal yaw so the door faces the sea (multiples of 90 only: footprints stay axis-aligned)
		float Scale;
		FVector2D Half;        // footprint half size after yaw+scale: X = Godot x, Y = Godot z (metres)
		float DoorX;           // door (ladder foot) offset from the centre along Godot x, |DoorX| <= 1.5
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
	/** The door lantern post's foot (Godot, on the ground): beside the door, in front of the house. */
	FVector LanternAt(int32 Spot);
	/** Inside any placed house's footprint grown by Margin (ground plane, Y ignored). */
	bool InFootprint(const FVector& P, float Margin);
	/** Where to head next to get from From to To without walking through a house. To itself when the segment misses
	 *  every footprint grown by Margin; else the corner (grown by Margin + 0.15) of the first footprint hit, the one
	 *  with the shorter way round that From can see; from inside a grown footprint, the nearest point just outside.
	 *  Near To a house's margin shrinks so a target close to a wall stays reachable. */
	FVector Detour(const FVector& From, const FVector& To, float Margin);
	/** A place a kid can stand at: P itself when it lies outside every footprint grown by Margin, else the nearest
	 *  point just outside (Margin + 0.15), through the nearest side (repeated where houses stand close). A bot's target
	 *  goes through this first, so an escape point that lands on a house cannot pin it against the wall. */
	FVector OutOf(const FVector& P, float Margin);
}
