#include "Hills.h"

namespace Hills
{
	float Depth(float X, float Z)
	{
		return FMath::Max(Z - 105.0f, FMath::Abs(X) - 160.0f - FMath::Max(0.0f, -Z) * 1.2f);
	}

	float Height(float X, float Z)
	{
		const float D = Depth(X, Z);
		if (D <= 0.0f)
		{
			return FLOOR_Y;
		}
		// rolling ridges (sums of slow sines: smooth, no noise texture), 0.07 .. 0.93
		const float N = 0.5f + 0.22f * FMath::Sin(X * 0.013f + 1.1f) + 0.13f * FMath::Sin(X * 0.031f + Z * 0.017f + 2.3f)
			+ 0.08f * FMath::Sin(X * 0.071f - Z * 0.043f + 0.7f);
		// out of the ground over the first 50 m (to +14), then ridges up to ~80 m further back
		return FLOOR_Y + FMath::SmoothStep(0.0f, 50.0f, D) * 44.0f + FMath::SmoothStep(20.0f, 250.0f, D) * 70.0f * N;
	}
}
