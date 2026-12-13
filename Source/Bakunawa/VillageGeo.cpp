#include "VillageGeo.h"
#include "Tune.h"
#include "Shore.h"

namespace VillageGeo
{
	FVector ClimbPoint(const FVector& P)
	{
		FVector Best(FMath::Clamp(P.X, -41.0, 41.0), 0.3, 1.0);
		double Bd = FVector2D(Best.X - P.X, Best.Z - P.Z).Size();
		for (float Dx : Tune::DOCK_XS)
		{
			const FVector C1(Dx + FMath::Clamp(P.X - Dx, -1.6, 1.6), 0.3, FMath::Clamp(P.Z, -11.0, 0.5));
			const FVector C2(Dx + FMath::Clamp(P.X - Dx, -4.4, 4.4), 0.3, FMath::Clamp(P.Z, -19.0, -12.0));
			for (const FVector& C : { C1, C2 })
			{
				const double D = FVector2D(C.X - P.X, C.Z - P.Z).Size();
				if (D < Bd)
				{
					Bd = D;
					Best = C;
				}
			}
		}
		return Best;
	}

	float DockOf(float X)
	{
		float Best = Tune::DOCK_XS[0];
		for (float D : Tune::DOCK_XS)
		{
			if (FMath::Abs(D - X) < FMath::Abs(Best - X))
			{
				Best = D;
			}
		}
		return Best;
	}

	// Docks are narrow walkways (z 1 .. -11.5) ending in a wide platform, so route through the
	// walkway's centre line and the shore.
	FVector Waypoint(const FVector& P, const FVector& Target)
	{
		const bool POn = P.Z < -0.5;
		const bool TOn = Target.Z < -0.5;
		const float Pd = DockOf(P.X);
		const float Td = DockOf(Target.X);
		if (POn && (!TOn || Td != Pd))
		{
			if (P.Z < -11.8 && FMath::Abs(P.X - Pd) > 1.5)
			{
				return FVector(Pd, 0, -11.0);
			}
			return FVector(Pd, 0, 2.5);
		}
		if (!POn && TOn)
		{
			if (FMath::Abs(P.X - Td) > 1.0)
			{
				return FVector(Td, 0, 2.5);
			}
			if (Target.Z < -11.8 && P.Z > -11.8 && FMath::Abs(Target.X - Td) > 1.5)
			{
				return FVector(Td, 0, -12.6);
			}
			return Target;
		}
		if (POn && TOn)
		{
			if (P.Z > -11.8 && Target.Z <= -11.8 && FMath::Abs(Target.X - Pd) > 1.5)
			{
				return FVector(Pd, 0, -12.6);
			}
			if (P.Z <= -11.8 && Target.Z > -11.8 && FMath::Abs(P.X - Pd) > 1.5)
			{
				return FVector(Pd, 0, -11.0);
			}
		}
		return Target;
	}
}

void VillageGeo::DockWalkway(float X, FVector& OutCentre, FVector& OutSize)
{
	// from the platform (z -11.5) to the shore (z 0): on the land its top would share the ground's plane and flicker
	OutSize = FVector(4.4, 0.4, 11.5);
	OutCentre = FVector(X, -0.2, -5.75);
}

bool VillageGeo::AtEdge(const FVector& P)
{
	const FVector C = ClimbPoint(P);
	if (FVector2D(C.X - P.X, C.Z - P.Z).Size() < 1.6)
	{
		return true;
	}
	// the bank's collision holds swimmers about a body radius past its waterline
	return FMath::Abs(P.X) <= 41.5 && P.Z >= Shore::Waterline(P.X) - 0.7;
}
