#include "Ground.h"
#include "Paths.h"

namespace Ground
{
	float GrassField(float X, float Z)
	{
		// the HLSL twin is Tools/make_assets.py GROUND_MASKS: change both together
		const float Wob = 1.3f * FMath::Sin(X * 0.29f + 1.3f) + 0.9f * FMath::Sin(Z * 0.23f + X * 0.11f + 0.7f)
			+ 0.6f * FMath::Sin(X * 0.83f - Z * 0.57f + 2.1f);
		const float P = 0.5f + 0.22f * FMath::Sin(X * 0.19f + Z * 0.13f + 0.4f) + 0.16f * FMath::Sin(X * 0.07f - Z * 0.31f + 1.9f)
			+ 0.12f * FMath::Sin(X * 0.47f + Z * 0.37f + 3.3f);
		const float Back = FMath::SmoothStep(31.0f, 34.0f, Z + Wob);
		const float Side = FMath::SmoothStep(37.5f, 40.5f, FMath::Abs(X) + Wob);
		const float Patch = FMath::SmoothStep(0.62f, 0.72f, P);
		return FMath::Max3(Back, Side, Patch);
	}

	float GrassAt(float X, float Z)
	{
		return GrassField(X, Z) * (1.0f - Paths::Field(X, Z));
	}
}
