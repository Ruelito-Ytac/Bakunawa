#include "Shore.h"
#include "Tune.h"
#include "Components/PrimitiveComponent.h"

namespace
{
	// Slope after the lip, for BankScale 1 (look pass 5, the user's "arc"): the beach rounds over into the sea along
	// y = -0.3 s^2 (s metres past the lip), from flat at the top to ~50 degrees at the water 2 m out, then levels off
	// under water. The first point under the water is the solid part's last (Shore::DryPoints).
	const FVector2D SLOPE[] = {
		{ -0.3, -0.027 }, { -0.6, -0.108 }, { -0.9, -0.243 }, { -1.2, -0.432 }, { -1.5, -0.675 }, { -1.8, -0.972 },
		{ -2.1, -1.323 }, { -2.6, -1.75 }, { -3.4, -2.3 }, { -4.8, -2.9 } };
}

float Shore::BankScale(float X)
{
	return 1.0f + 0.12f * FMath::Sin(0.23f * X + 1.3f) + 0.06f * FMath::Sin(0.61f * X + 0.4f) + 0.02f * FMath::Sin(1.7f * X);
}

float Shore::LipEdge(float X)
{
	const float E = -0.38f + 0.2f * FMath::Sin(0.37f * X + 0.5f) + 0.07f * FMath::Sin(1.13f * X + 2.0f);
	// in front of a dock the planks start at the old edge: no lip there (it would poke through them)
	float Fade = 1.0f;
	for (float D : Tune::DOCK_XS)
	{
		Fade = FMath::Min(Fade, FMath::Clamp((FMath::Abs(X - D) - 2.6f) / 1.5f, 0.0f, 1.0f));
	}
	return E * Fade;
}

void Shore::BankProfile(float X, TArray<FVector2D>& Out)
{
	const double K = BankScale(X);
	const double E = LipEdge(X);
	Out.Reset(2 + UE_ARRAY_COUNT(SLOPE));
	Out.Add(FVector2D(0.0, 0.0));
	const double Lip = FMath::Min(E, -0.01);
	const double LipY = 0.05 * Lip;          // ~3 degrees: walkable, drains toward the sea
	Out.Add(FVector2D(Lip, LipY));
	for (const FVector2D& P : SLOPE)
	{
		Out.Add(FVector2D(Lip + P.X * K, LipY + P.Y));   // the arc starts where the lip ends
	}
}

float Shore::Waterline(float X)
{
	TArray<FVector2D> P;
	BankProfile(X, P);
	for (int32 I = 1; I < P.Num(); ++I)
	{
		if (P[I].Y <= Tune::SEA_Y)
		{
			const double T = (Tune::SEA_Y - P[I - 1].Y) / (P[I].Y - P[I - 1].Y);
			return float(FMath::Lerp(P[I - 1].X, P[I].X, T));
		}
	}
	return float(P.Last().X);
}

float Shore::BankHeight(float X, float Z)
{
	if (Z >= 0.0f)
	{
		return 0.0f;
	}
	TArray<FVector2D> P;
	BankProfile(X, P);
	for (int32 I = 1; I < P.Num(); ++I)
	{
		if (Z >= P[I].X)
		{
			const double T = (Z - P[I - 1].X) / (P[I].X - P[I - 1].X);
			return float(FMath::Lerp(P[I - 1].Y, P[I].Y, T));
		}
	}
	return float(P.Last().Y);
}

TArray<Shore::FRock> Shore::Rocks(int32 NumKinds)
{
	// clusters of 2-5 along the visible coast, gaps between them
	TArray<FRock> Out;
	if (NumKinds <= 0)
	{
		return Out;
	}
	FRandomStream R(7031);
	for (float X = -130.0f; X < 130.0f;)
	{
		const int32 N = R.FRand() < 0.25f ? 0 : R.RandRange(2, 5);
		for (int32 K = 0; K < N; ++K)
		{
			const float Size = R.FRandRange(0.5f, 1.2f) * (K == 0 ? 1.35f : 1.0f);
			const float Xr = X + R.FRandRange(-0.4f, 0.4f);
			bool bClear = true;
			for (float D : Tune::DOCK_XS)
			{
				bClear &= FMath::Abs(Xr - D) >= 2.6f + Size * 0.5f;
			}
			const float W = Waterline(Xr);
			// at the waterline, half in the water (look pass 5: none up on the sand's curve, which stays clean); bedded at
			// their seaward side, where the bank is lowest under them
			const float Z = FMath::Lerp(W - 0.5f, W + 0.15f, R.FRand());
			const float Yaw = R.FRandRange(0.0f, 360.0f);
			const int32 Kind = R.RandRange(0, NumKinds - 1);
			if (bClear)
			{
				Out.Add({ Kind, FVector(Xr, BankHeight(Xr, Z - 0.5f * Size) - 0.05f * Size, Z), Yaw, Size });
			}
			X += Size * 0.6f;
		}
		X += R.FRandRange(2.5f, 7.0f);
	}
	return Out;
}

void Shore::SetupBankCollision(UPrimitiveComponent* C)
{
	// blocks everything, the camera too (it never rises above the ground, so it only stops a camera going under the
	// sand); walkable only up to 30 degrees: the ~3 degree lip is ground, the >= 46 degree slope slides kids in
	C->SetCollisionProfileName(TEXT("BlockAll"));
	C->SetWalkableSlopeOverride(FWalkableSlopeOverride(WalkableSlope_Decrease, 30.0f));
}

FVector Shore::SwimEntry(const FVector& P)
{
	if (FMath::Abs(P.X) > 200.0f)
	{
		return P;
	}
	TArray<FVector2D> Prof;
	BankProfile(P.X, Prof);
	const double Clear = Prof[DryPoints - 1].X - Tune::KID_RADIUS - 0.05;   // the capsule just off the solid part
	return FVector(P.X, P.Y, FMath::Min(P.Z, Clear));
}

TArray<Shore::FPebble> Shore::Pebbles()
{
	// Stones every ~0.45 m along the coast in slow clusters (0..3 per step), in the shallows and at the waterline, half
	// sunk; none on the dry sand's curve above it (look pass 5). Clear of the docks by 3.6 m: the walkway and piles,
	// and the dock-side spots swimmers climb out at (1.6 m off the walkway).
	TArray<FPebble> Out;
	FRandomStream R(4242);
	auto NearDock = [](float X, float Clear)
	{
		for (float D : Tune::DOCK_XS)
		{
			if (FMath::Abs(X - D) < Clear)
			{
				return true;
			}
		}
		return false;
	};
	auto Place = [&Out](int32 Kind, float X, float Z, float Size, float Sink, float Yaw)
	{
		FPebble P;
		P.Kind = Kind;
		P.Size = Size;
		P.YawDeg = Yaw;
		P.PosG = FVector(X, BankHeight(X, Z) - Sink * Size, Z);
		Out.Add(P);
	};
	for (float X = -150.0f; X <= 150.0f; X += 0.45f)
	{
		if (NearDock(X, 3.6f))
		{
			continue;
		}
		const float Wl = Waterline(X);
		const float Dens = 0.5f + 0.5f * FMath::Sin(X * 0.21f + 0.8f) * FMath::Sin(X * 0.053f + 2.0f);
		const int32 N = FMath::Max(0, FMath::RoundToInt(Dens * 3.0f + R.FRandRange(-0.4f, 0.6f)));
		for (int32 I = 0; I < N; ++I)
		{
			const float Px = X + R.FRandRange(-0.2f, 0.2f);
			const float Pz = FMath::Min(Wl - 2.8f + 3.2f * FMath::Pow(R.FRand(), 0.6f), -0.6f);
			Place(R.RandRange(0, 2), Px, Pz, R.FRandRange(0.18f, 0.55f), 0.35f, R.FRandRange(0.0f, 360.0f));
		}
	}
	// a few big boulders flanking the village, at the water's edge
	for (float X = 47.0f; X <= 150.0f; X += 5.5f)
	{
		for (float Sgn : { -1.0f, 1.0f })
		{
			if (R.FRand() < 0.45f)
			{
				const float Px = Sgn * (X + R.FRandRange(-1.5f, 1.5f));
				const float Pz = FMath::Min(Waterline(Px) + R.FRandRange(-1.5f, 0.6f), -0.6f);
				Place(3, Px, Pz, R.FRandRange(1.2f, 2.4f), 0.4f, R.FRandRange(0.0f, 360.0f));
			}
		}
	}
	return Out;
}
