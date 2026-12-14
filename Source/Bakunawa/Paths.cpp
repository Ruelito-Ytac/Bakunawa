#include "Paths.h"
#include "HouseKit.h"
#include "Tune.h"

namespace Paths
{
	namespace
	{
		constexpr float STREET_W = 1.0f, WALK_W = 0.9f, LANE_W = 0.8f, STEP_W = 0.7f;

		float SegDist(const FSeg& S, float X, float Z)
		{
			const FVector2D P(X, Z), AB = S.B - S.A;
			const float L2 = AB.SizeSquared();
			const float T = L2 > 1e-6f ? FMath::Clamp(FVector2D::DotProduct(P - S.A, AB) / L2, 0.0f, 1.0f) : 0.0f;
			return FVector2D::Distance(P, S.A + AB * T);
		}

		TArray<FSeg> Build()
		{
			TArray<FSeg> S;
			auto Chain = [&S](std::initializer_list<FVector2D> Pts, float W)
			{
				const FVector2D* P = Pts.begin();
				for (int32 I = 1; I < int32(Pts.size()); ++I)
				{
					S.Add({ P[I - 1], P[I], W });
				}
			};
			// the street between the two rows of houses: it bends round the big houses, with the three inland
			// torches standing at its edge
			Chain({ { -41, 19.6 }, { -27, 19.8 }, { -19, 21.2 }, { -12, 23.4 }, { -3, 24.2 }, { 4, 23.8 }, { 12, 22.8 },
				{ 18, 21.2 }, { 26, 19.8 }, { 41, 19.6 } }, STREET_W);
			// the walk along the front row, just above the beach (it passes under the bell)
			Chain({ { -41, 8.5 }, { -27.2, 8.7 }, { -17, 9.1 }, { -6, 9.4 }, { 6, 9.4 }, { 17, 9.1 }, { 27.2, 8.7 },
				{ 41, 8.5 } }, WALK_W);
			// Lolo's drum stands on a round plaza
			S.Add({ { 0, 10.2 }, { 0, 10.2 }, 3.2f });
			// lanes up from the walk to the street, between the front houses
			S.Add({ { -27.2, 8.7 }, { -27.0, 19.8 }, LANE_W });
			S.Add({ { -17.0, 9.1 }, { -17.4, 21.6 }, LANE_W });
			S.Add({ { -0.5, 12.0 }, { -2.0, 24.1 }, LANE_W });
			S.Add({ { 17.0, 9.1 }, { 17.8, 21.3 }, LANE_W });
			S.Add({ { 27.2, 8.7 }, { 27.0, 19.8 }, LANE_W });
			// a step from every door that is not already on a path
			for (int32 H = 0; H < 12; ++H)
			{
				const FVector Door = HouseKit::Place(H).Door;
				FSeg Best;
				float BestD = BIG_NUMBER;
				for (const FSeg& Q : S)
				{
					// the nearest point of the street / walk (not a lane: a step joins the path in front of it)
					if (Q.A == Q.B || Q.HalfW == LANE_W || Q.HalfW == STEP_W)
					{
						continue;
					}
					const float D = SegDist(Q, Door.X, Door.Z);
					if (D < BestD)
					{
						BestD = D;
						Best = Q;
					}
				}
				if (BestD > 0.45f)
				{
					const FVector2D AB = Best.B - Best.A;
					const float T = FMath::Clamp(FVector2D::DotProduct(FVector2D(Door.X, Door.Z) - Best.A, AB) / AB.SizeSquared(), 0.0f, 1.0f);
					const FVector2D On = Best.A + AB * T;
					S.Add({ FVector2D(Door.X, Door.Z), On, STEP_W });
				}
			}
			return S;
		}

		/** A little wander on the paths' edges, so they are not ruled lines. */
		float Wob(float X, float Z)
		{
			return 0.15f * FMath::Sin(X * 1.7f + Z * 0.9f) + 0.1f * FMath::Sin(X * 0.6f - Z * 2.3f + 1.1f);
		}
	}

	const TArray<FSeg>& Segments()
	{
		static const TArray<FSeg> S = Build();
		return S;
	}

	float Field(float X, float Z)
	{
		float Best = BIG_NUMBER;
		for (const FSeg& S : Segments())
		{
			Best = FMath::Min(Best, SegDist(S, X, Z) - S.HalfW);
		}
		return 1.0f - FMath::SmoothStep(0.0f, FADE, Best + Wob(X, Z));
	}

	TArray<FStone> Stones()
	{
		FRandomStream R(20261214);
		TArray<FStone> Out;
		auto Free = [&Out](const FVector& P, float Side)
		{
			if (Field(P.X, P.Z) < 0.5f || P.Z < 8.0f || HouseKit::InFootprint(P, Side * 0.5f)
				|| FlatDist(P, FVector(0, 0, 10.2)) < 1.5f
				|| FlatDist(P, Tune::BELL_POS + FVector(1.6, 0, 0)) < 0.6f || FlatDist(P, Tune::BELL_POS - FVector(1.6, 0, 0)) < 0.6f)
			{
				return false;
			}
			for (const FVector& T : Tune::TORCH_SPOTS)
			{
				if (FlatDist(P, T) < 0.6f + Side * 0.5f)
				{
					return false;
				}
			}
			for (const FStone& O : Out)
			{
				const float Need = FMath::Max(0.46f, 0.56f * (Side + TILE_M * O.Scale));
				if (FlatDist(P, O.PosG) < Need)
				{
					return false;
				}
			}
			return true;
		};
		for (const FSeg& S : Segments())
		{
			const FVector2D AB = S.B - S.A;
			const float Len = AB.Size();
			const FVector2D Dir = Len > 1e-3f ? AB / Len : FVector2D(1, 0);
			const FVector2D Side(-Dir.Y, Dir.X);
			const float Area = Len > 1e-3f ? Len * 2.0f * S.HalfW : PI * S.HalfW * S.HalfW;
			const int32 Tries = FMath::CeilToInt(Area * 6.0f);
			const float Along = FMath::RadiansToDegrees(FMath::Atan2(Dir.X, -Dir.Y));   // Unreal yaw of the path's line
			for (int32 I = 0; I < Tries; ++I)
			{
				FVector2D P;
				if (Len > 1e-3f)
				{
					P = S.A + Dir * R.FRandRange(0.0f, Len) + Side * R.FRandRange(-0.85f, 0.85f) * S.HalfW;
				}
				else
				{
					const float A = R.FRandRange(0.0f, 2.0f * PI), Rad = S.HalfW * FMath::Sqrt(R.FRand());
					P = S.A + FVector2D(FMath::Cos(A), FMath::Sin(A)) * Rad;
				}
				const float Scale = R.FRandRange(0.42f, 0.62f);
				const FVector G(P.X, SHOW - TILE_THICK * Scale, P.Y);
				if (R.FRand() < 0.18f || !Free(G, TILE_M * Scale))
				{
					continue;   // the odd gap: a trodden path, not a paved one
				}
				Out.Add({ G, float(Along + R.FRandRange(-18.0f, 18.0f)), Scale, R.RandRange(0, 3) });
			}
		}
		return Out;
	}
}
