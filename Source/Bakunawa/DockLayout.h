// The docks' visible pieces (FANTASTIC - Village Pack meshes), Godot space. The walkway (4.4 m wide, z 0 .. -11.5)
// and the platform (10 x 8 m, z -11.5 .. -19.5) keep their old collision boxes, hidden; these only dress them.
#pragma once

#include "CoreMinimal.h"

namespace DockLayout
{
	enum EKind : int32 { Bridge, Deck, Piling, Mooring, Count };

	struct FPiece
	{
		int32 Kind = Bridge;
		FVector PosG = FVector::ZeroVector;   // the mesh's origin, Godot metres
		float YawDeg = 0.0f;                 // Unreal yaw
		FVector Scale = FVector::OneVector;  // mesh scale
	};

	/** Every piece of the dock whose walkway runs out from x = DockX. */
	TArray<FPiece> Pieces(float DockX);

	/** A piece's box in Godot space (from the meshes' measured bounds). */
	void Bounds(const FPiece& P, FVector& MinG, FVector& MaxG);

	/** Height of a piece's walking surface (Bridge, Deck): where the planks' tops are, Godot y. */
	float DeckTop(const FPiece& P);
}
