#include "Shore.h"
#include "Tune.h"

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
