#include "DockLayout.h"

namespace
{
	// measured bounds of each mesh (cm, local): min, max; plank top height for the decks
	struct FMeshFacts { FVector Min, Max; float TopCm; };
	const FMeshFacts FACTS[DockLayout::Count] = {
		{ FVector(-101, -230, 5), FVector(98, 212, 148), 46.0f },   // SM_PROP_bridge_wood_01: planks top 38..54
		{ FVector(-135, -269, -35), FVector(156, 310, 30), 20.0f },  // SM_PROP_walkway_wood: planks top 9..27
		{ FVector(-38, -33, 0), FVector(30, 22, 484), 484.0f },      // SM_PROP_wall_wood_post_03
		{ FVector(-57, -58, 0), FVector(58, 45, 582), 582.0f } };    // SM_PROP_wall_wood_post_01
}

TArray<DockLayout::FPiece> DockLayout::Pieces(float DockX)
{
	TArray<FPiece> Out;
	// walkway: three bridge pieces end to end, z 0 .. -11.5, stretched across to the walkway's 4.4 m. Yaw -90 turns the
	// mesh's length (+Y) toward the sea; a local (x, y) then sits at Godot (-x, -y) from the origin, so the origin is
	// offset by the bounds' centre to centre each piece.
	{
		const FMeshFacts& F = FACTS[Bridge];
		const FVector C = (F.Min + F.Max) * 0.5;
		const double Len = 11.5 / 3.0;
		const FVector S(4.4 * 100.0 / (F.Max.X - F.Min.X), Len * 100.0 / (F.Max.Y - F.Min.Y), 1.0);
		for (int32 I = 0; I < 3; ++I)
		{
			const double Zc = -(I + 0.5) * Len;
			Out.Add({ Bridge, FVector(DockX + C.X * S.X / 100.0, -F.TopCm / 100.0, Zc + C.Y * S.Y / 100.0), -90.0f, S });
		}
	}
	// platform: 2 x 3 plank decks over x DockX +-5, z -11.5 .. -19.5 (yaw 0: mesh +Y along Godot +x, +X toward the sea)
	{
		const FMeshFacts& F = FACTS[Deck];
		const FVector C = (F.Min + F.Max) * 0.5;
		const double Along = 5.0, Across = 8.0 / 3.0;
		const FVector S(Across * 100.0 / (F.Max.X - F.Min.X), Along * 100.0 / (F.Max.Y - F.Min.Y), 1.0);
		for (int32 I = 0; I < 2; ++I)
		{
			for (int32 J = 0; J < 3; ++J)
			{
				const double Xc = DockX + (I - 0.5) * Along;
				const double Zc = -11.5 - (J + 0.5) * Across;
				Out.Add({ Deck, FVector(Xc - C.Y * S.Y / 100.0, -F.TopCm / 100.0, Zc + C.X * S.X / 100.0), 0.0f, S });
			}
		}
	}
	// pilings under the walkway's joints and the platform's edges: tops just under the planks, feet in the sea bed
	const FVector2D Piles[] = { { -1.95, -3.83 }, { 1.95, -3.83 }, { -1.95, -7.67 }, { 1.95, -7.67 }, { -1.95, -11.2 },
		{ 1.95, -11.2 }, { -2.4, -19.25 }, { 2.4, -19.25 }, { -4.75, -15.5 }, { 4.75, -15.5 } };
	for (int32 I = 0; I < UE_ARRAY_COUNT(Piles); ++I)
	{
		Out.Add({ Piling, FVector(DockX + Piles[I].X, -2.6, Piles[I].Y), float((I * 67) % 360), FVector(0.5) });
	}
	// banded mooring posts at the platform's corners, rising ~0.85 m above the planks
	const FVector2D Corners[] = { { -4.75, -11.75 }, { 4.75, -11.75 }, { -4.75, -19.25 }, { 4.75, -19.25 } };
	for (int32 I = 0; I < UE_ARRAY_COUNT(Corners); ++I)
	{
		Out.Add({ Mooring, FVector(DockX + Corners[I].X, -1.6, Corners[I].Y), float((I * 101) % 360), FVector(0.3, 0.3, 0.42) });
	}
	return Out;
}

void DockLayout::Bounds(const FPiece& P, FVector& MinG, FVector& MaxG)
{
	const FMeshFacts& F = FACTS[P.Kind];
	const FRotator Rot(0.0f, P.YawDeg, 0.0f);
	MinG = FVector(1e9);
	MaxG = FVector(-1e9);
	for (int32 I = 0; I < 8; ++I)
	{
		const FVector L((I & 1) ? F.Max.X : F.Min.X, (I & 2) ? F.Max.Y : F.Min.Y, (I & 4) ? F.Max.Z : F.Min.Z);
		const FVector U = Rot.RotateVector(L * P.Scale);
		const FVector G = P.PosG + FVector(U.Y, U.Z, -U.X) / 100.0;
		MinG = MinG.ComponentMin(G);
		MaxG = MaxG.ComponentMax(G);
	}
}

float DockLayout::DeckTop(const FPiece& P)
{
	return float(P.PosG.Y + FACTS[P.Kind].TopCm * P.Scale.Z / 100.0);
}
