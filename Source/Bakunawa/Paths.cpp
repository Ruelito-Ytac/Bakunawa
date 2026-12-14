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
			int32 Id = 0;
			auto Chain = [&S, &Id](std::initializer_list<FVector2D> Pts, float W, bool bPaved)
			{
				const FVector2D* P = Pts.begin();
				for (int32 I = 1; I < int32(Pts.size()); ++I)
				{
					S.Add({ P[I - 1], P[I], W, bPaved, Id });
				}
				++Id;
			};
			auto One = [&S, &Id](const FVector2D& A, const FVector2D& B, float W, bool bPaved) { S.Add({ A, B, W, bPaved, Id++ }); };
			// the street between the two rows of houses: it bends round the big houses, with the three inland
			// torches standing at its edge
			Chain({ { -41, 19.6 }, { -27, 19.8 }, { -19, 21.2 }, { -12, 23.4 }, { -3, 24.2 }, { 4, 23.8 }, { 12, 22.8 },
				{ 18, 21.2 }, { 26, 19.8 }, { 41, 19.6 } }, STREET_W, true);
			// the walk along the front row, just above the beach (it passes under the bell)
			Chain({ { -41, 8.5 }, { -27.2, 8.7 }, { -17, 9.1 }, { -6, 9.4 }, { 6, 9.4 }, { 17, 9.1 }, { 27.2, 8.7 },
				{ 41, 8.5 } }, WALK_W, true);
			// Lolo's drum stands on a round plaza
			One({ 0, 10.2 }, { 0, 10.2 }, 3.2f, true);
			// dirt lanes up from the walk to the street, between the front houses: trodden, so they bend (ground grill:
			// a ruled line read as drawn)
			auto Lane = [&Chain](const FVector2D& A, const FVector2D& B, float Bend)
			{
				const FVector2D D = (B - A).GetSafeNormal();
				const FVector2D M = (A + B) * 0.5f + FVector2D(-D.Y, D.X) * Bend;
				Chain({ A, M, B }, LANE_W, false);
			};
			Lane({ -27.2, 8.7 }, { -27.0, 19.8 }, 0.5f);
			Lane({ -17.0, 9.1 }, { -17.4, 21.6 }, -0.5f);
			Lane({ -0.5, 12.0 }, { -2.0, 24.1 }, 0.45f);
			Lane({ 17.0, 9.1 }, { 17.8, 21.3 }, 0.5f);
			Lane({ 27.2, 8.7 }, { 27.0, 19.8 }, -0.5f);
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
					One(FVector2D(Door.X, Door.Z), On, STEP_W, false);
				}
			}
			return S;
		}

		/** A little wander on the dirt paths' edges, so they are not ruled lines. */
		float Wob(float X, float Z)
		{
			return 0.15f * FMath::Sin(X * 1.7f + Z * 0.9f) + 0.1f * FMath::Sin(X * 0.6f - Z * 2.3f + 1.1f);
		}

		/** A dirt path is wider in places and narrower in others, over several metres. */
		float WideWob(float X, float Z)
		{
			return 0.11f * FMath::Sin(X * 0.31f + Z * 0.47f + 0.9f) + 0.07f * FMath::Sin(X * 0.77f - Z * 0.29f + 2.2f);
		}

		/** The paving's edge wanders less: laid by hand along a string, not ruled. */
		float PaveWob(float X, float Z)
		{
			return 0.05f * FMath::Sin(X * 0.83f + Z * 0.31f + 0.4f) + 0.04f * FMath::Sin(X * 0.37f - Z * 0.71f + 2.3f);
		}

		/** Signed distance from one stretch's edge (negative inside). A plaza's radius wanders (PLAZA_WOBBLE). */
		float SegEdge(const FSeg& S, float X, float Z)
		{
			if (S.A == S.B)
			{
				const FVector2D D = FVector2D(X, Z) - S.A;
				const float Th = FMath::Atan2(D.Y, D.X);
				return D.Size() - (S.HalfW + 0.18f * FMath::Sin(3.0f * Th + 0.7f) + 0.08f * FMath::Sin(5.0f * Th + 2.0f));
			}
			return SegDist(S, X, Z) - S.HalfW;
		}

		/** Dist and PavedDist in one pass: each path (a chain) is the plain union of its stretches, so a chain bends
		 *  without bulging; different paths join smoothly (JOIN). */
		void Dists(float X, float Z, float& All, float& Paved)
		{
			All = Paved = BIG_NUMBER;
			const TArray<FSeg>& Segs = Segments();
			int32 I = 0;
			while (I < Segs.Num())
			{
				const int32 Id = Segs[I].Path;
				const bool bPaved = Segs[I].bPaved;
				float D = BIG_NUMBER;
				for (; I < Segs.Num() && Segs[I].Path == Id; ++I)
				{
					D = FMath::Min(D, SegEdge(Segs[I], X, Z));
				}
				D += bPaved ? PaveWob(X, Z) : Wob(X, Z) + WideWob(X, Z);
				if (D > All + JOIN && D > Paved + JOIN)
				{
					continue;   // too far to touch either union
				}
				All = All >= BIG_NUMBER ? D : Join(All, D);
				if (bPaved)
				{
					Paved = Paved >= BIG_NUMBER ? D : Join(Paved, D);
				}
			}
		}
	}

	float Join(float A, float B)
	{
		const float H = FMath::Max(JOIN - FMath::Abs(A - B), 0.0f) / JOIN;
		return FMath::Min(A, B) - H * H * JOIN * 0.25f;
	}

	const TArray<FSeg>& Segments()
	{
		static const TArray<FSeg> S = Build();
		return S;
	}

	float Dist(float X, float Z)
	{
		float All, Paved;
		Dists(X, Z, All, Paved);
		return All;
	}

	float PavedDist(float X, float Z)
	{
		float All, Paved;
		Dists(X, Z, All, Paved);
		return Paved;
	}

	float Field(float X, float Z)
	{
		return 1.0f - FMath::SmoothStep(0.0f, FADE, Dist(X, Z));
	}

	float PavedField(float X, float Z)
	{
		return 1.0f - FMath::SmoothStep(0.0f, PAVED_FADE, PavedDist(X, Z));
	}
}
