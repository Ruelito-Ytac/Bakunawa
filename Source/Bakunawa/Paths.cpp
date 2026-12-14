#include "Paths.h"
#include "HouseKit.h"
#include "Tune.h"

namespace Paths
{
	namespace
	{
		// half widths: the paved street 2.5 m wide, the paved walk 2 m, dirt lanes 1.6 m, door steps 1.4 m
		constexpr float STREET_W = 1.25f, WALK_W = 1.0f, LANE_W = 0.8f, STEP_W = 0.7f;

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
			auto Chain = [&S](std::initializer_list<FVector2D> Pts, float W, bool bPaved)
			{
				const FVector2D* P = Pts.begin();
				for (int32 I = 1; I < int32(Pts.size()); ++I)
				{
					S.Add({ P[I - 1], P[I], W, bPaved });
				}
			};
			// the street between the two rows of houses: it bends round the big houses, with the three inland
			// torches standing at its edge
			Chain({ { -41, 19.6 }, { -27, 19.8 }, { -19, 21.2 }, { -12, 23.4 }, { -3, 24.2 }, { 4, 23.8 }, { 12, 22.8 },
				{ 18, 21.2 }, { 26, 19.8 }, { 41, 19.6 } }, STREET_W, true);
			// the walk along the front row, just above the beach (it passes under the bell)
			Chain({ { -41, 8.5 }, { -27.2, 8.7 }, { -17, 9.1 }, { -6, 9.4 }, { 6, 9.4 }, { 17, 9.1 }, { 27.2, 8.7 },
				{ 41, 8.5 } }, WALK_W, true);
			// Lolo's drum stands on a round plaza
			S.Add({ { 0, 10.2 }, { 0, 10.2 }, 3.2f, true });
			// dirt lanes up from the walk to the street, between the front houses
			S.Add({ { -27.2, 8.7 }, { -27.0, 19.8 }, LANE_W, false });
			S.Add({ { -17.0, 9.1 }, { -17.4, 21.6 }, LANE_W, false });
			S.Add({ { -0.5, 12.0 }, { -2.0, 24.1 }, LANE_W, false });
			S.Add({ { 17.0, 9.1 }, { 17.8, 21.3 }, LANE_W, false });
			S.Add({ { 27.2, 8.7 }, { 27.0, 19.8 }, LANE_W, false });
			// a dirt step from every door that is not already on a path
			for (int32 H = 0; H < 12; ++H)
			{
				const FVector Door = HouseKit::Place(H).Door;
				FSeg Best;
				float BestD = BIG_NUMBER;
				for (const FSeg& Q : S)
				{
					// the nearest point of the street / walk (not the plaza or a lane: a step joins the path in front)
					if (Q.A == Q.B || !Q.bPaved)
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
					S.Add({ FVector2D(Door.X, Door.Z), On, STEP_W, false });
				}
			}
			return S;
		}

		/** A little wander on the dirt paths' edges, so they are not ruled lines. */
		float Wob(float X, float Z)
		{
			return 0.15f * FMath::Sin(X * 1.7f + Z * 0.9f) + 0.1f * FMath::Sin(X * 0.6f - Z * 2.3f + 1.1f);
		}

		/** 0..1 of one stretch at (X, Z): 1 within HalfW, fading out over its edge. */
		float SegField(const FSeg& S, float X, float Z)
		{
			const float D = SegDist(S, X, Z) - S.HalfW;
			return S.bPaved ? 1.0f - FMath::SmoothStep(0.0f, PAVED_FADE, D) : 1.0f - FMath::SmoothStep(0.0f, FADE, D + Wob(X, Z));
		}
	}

	const TArray<FSeg>& Segments()
	{
		static const TArray<FSeg> S = Build();
		return S;
	}

	float Field(float X, float Z)
	{
		float Best = 0.0f;
		for (const FSeg& S : Segments())
		{
			Best = FMath::Max(Best, SegField(S, X, Z));
		}
		return Best;
	}

	float PavedField(float X, float Z)
	{
		float Best = 0.0f;
		for (const FSeg& S : Segments())
		{
			if (S.bPaved)
			{
				Best = FMath::Max(Best, SegField(S, X, Z));
			}
		}
		return Best;
	}
}
