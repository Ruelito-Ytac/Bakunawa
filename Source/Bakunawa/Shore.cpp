#include "Shore.h"
#include "Tune.h"
#include "Components/PrimitiveComponent.h"

namespace
{
	// Slope after the lip, for BankScale 1: rounded shoulder, ~50 degrees down past the waterline, gentler under water.
	const FVector2D SLOPE[] = {
		{ -0.07, -0.12 }, { -0.27, -0.40 }, { -0.59, -0.84 }, { -0.89, -1.26 },
		{ -1.27, -1.66 }, { -2.07, -2.14 }, { -3.37, -2.74 } };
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
	Out.Add(FVector2D(Lip, 0.05 * Lip));   // ~3 degrees: walkable, drains toward the sea
	for (const FVector2D& P : SLOPE)
	{
		Out.Add(FVector2D(Lip + P.X * K, P.Y));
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
			const float W = Waterline(Xr), Lip = FMath::Min(LipEdge(Xr), -0.01f);
			// 40% on the lip's edge, overhanging the shoulder (they break the edge's outline from the play camera), the
			// rest at the waterline; bedded at their seaward side, where the bank is lowest under them
			const float Z = R.FRand() < 0.4f ? Lip + R.FRandRange(0.05f, 0.22f) * Size : FMath::Lerp(W - 0.5f, W + 0.2f, R.FRand());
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
