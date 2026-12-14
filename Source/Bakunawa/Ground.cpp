#include "Ground.h"
#include "Paths.h"

namespace Ground
{
	float SandEdge(float X)
	{
		// the HLSL twin is Tools/make_assets.py GROUND_MASKS (sandEdge): change both together
		return SAND_TO + 1.2f * FMath::Sin(X * 0.21f + 0.6f) + 0.5f * FMath::Sin(X * 0.53f + 2.1f) + 0.2f * FMath::Sin(X * 1.37f + 0.3f);
	}

	float SandAt(float X, float Z)
	{
		const float E = SandEdge(X);
		return 1.0f - FMath::SmoothStep(E - SAND_BLEND, E + SAND_BLEND, Z);
	}

	float GrassField(float X, float Z)
	{
		return 1.0f - SandAt(X, Z);
	}

	float GrassAt(float X, float Z)
	{
		return GrassField(X, Z) * (1.0f - Paths::Field(X, Z));
	}
}
