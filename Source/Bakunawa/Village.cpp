#include "Village.h"
#include "HouseKit.h"
#include "Look.h"

namespace Village
{
	void Hurt(FInjury& I)
	{
		I.bOn = true;
		I.T = 0.0f;
		I.Pips = 0;
	}

	bool HealHit(FInjury& I)
	{
		if (!I.bOn)
		{
			return false;
		}
		I.Pips += 1;
		if (I.Pips >= Tune::HEAL_HITS)
		{
			I = FInjury();
			return true;
		}
		return false;
	}

	bool TickInjury(FInjury& I, float Dt)
	{
		if (!I.bOn)
		{
			return false;
		}
		I.T += Dt;
		if (I.T >= Tune::INJURY_SECS)
		{
			I = FInjury();
			return true;
		}
		return false;
	}

	bool ShouldDodge(const FVector& Pos, const FVector& SlamC, bool bFrozen, bool bInjured)
	{
		return !bFrozen && !bInjured && FlatDist(Pos, SlamC) < Tune::SLAM_R + Tune::DODGE_SENSE;
	}

	bool Caught(const FVector& Pos, const FVector& SlamC)
	{
		return FlatDist(Pos, SlamC) < Tune::SLAM_R;
	}

	namespace
	{
		FVector OnLand(FVector P)
		{
			P.Y = 0.0;
			P.X = FMath::Clamp(P.X, -40.0, 40.0);
			P.Z = FMath::Clamp(P.Z, 1.6, 34.0);
			return P;
		}

		/** Out along Dir from C, then further out in 0.5 m steps while it lands on a house. */
		FVector OutAlong(const FVector& C, const FVector& Dir)
		{
			FVector P = OnLand(C + Dir * (Tune::SLAM_R + Tune::DODGE_OUT));
			for (int32 I = 1; I <= 6 && HouseKit::InFootprint(P, 0.4f); ++I)
			{
				P = OnLand(C + Dir * (Tune::SLAM_R + Tune::DODGE_OUT + 0.5 * I));
			}
			if (HouseKit::InFootprint(P, 0.4f))
			{
				P = OnLand(HouseKit::OutOf(P, 0.4f));
			}
			return P;
		}
	}

	FVector DodgeTarget(const FVector& Pos, const FVector& SlamC, const FVector& FallbackDir)
	{
		const FVector C(SlamC.X, 0.0, SlamC.Z);
		FVector Dir(Pos.X - C.X, 0.0, Pos.Z - C.Z);
		if (Dir.Size() < 0.3)
		{
			Dir = FVector(FallbackDir.X, 0.0, FallbackDir.Z);
		}
		Dir = Dir.GetSafeNormal();
		if (Dir.IsNearlyZero())
		{
			Dir = FVector(0, 0, 1);
		}
		// the straight way first, then turning further each side, up to straight back: the first way that ends
		// outside the circle and off the houses wins; if none does, the point farthest from the centre
		static const float Turns[] = { 0.0f, 60.0f, -60.0f, 90.0f, -90.0f, 120.0f, -120.0f, 180.0f };
		FVector Far = FVector::ZeroVector;
		double FarD = -1.0;
		for (const float Deg : Turns)
		{
			const FVector P = OutAlong(C, Dir.RotateAngleAxis(Deg, FVector(0, 1, 0)));
			const double FromC = FlatDist(P, C);
			if (FromC >= Tune::SLAM_R + Tune::DODGE_SENSE && !HouseKit::InFootprint(P, 0.4f))
			{
				return P;
			}
			if (FromC > FarD)
			{
				FarD = FromC;
				Far = P;
			}
		}
		return Far;
	}

	float ReactDelay(float U)
	{
		return FMath::Lerp(Tune::DODGE_REACT_MIN, Tune::DODGE_REACT_MAX, FMath::Clamp(U, 0.0f, 1.0f));
	}

	float DriftDelay(float U)
	{
		return FMath::Lerp(Tune::DRIFT_MIN, Tune::DRIFT_MAX, FMath::Clamp(U, 0.0f, 1.0f));
	}

	int32 PickSpot(TArrayView<const FVector> Spots, TArrayView<const bool> Taken, const FVector& From, float MaxR, float U)
	{
		TArray<int32, TInlineAllocator<32>> Free;
		for (int32 I = 0; I < Spots.Num(); ++I)
		{
			if (!(Taken.IsValidIndex(I) && Taken[I]) && FlatDist(Spots[I], From) <= MaxR)
			{
				Free.Add(I);
			}
		}
		if (Free.Num() == 0)
		{
			return -1;
		}
		return Free[FMath::Clamp(int32(FMath::Clamp(U, 0.0f, 1.0f) * Free.Num()), 0, Free.Num() - 1)];
	}

	int32 ActiveCount(TArrayView<const bool> Dry, TArrayView<const bool> Hurt)
	{
		int32 C = 0;
		for (int32 I = 0; I < Dry.Num(); ++I)
		{
			C += (Dry[I] && !(Hurt.IsValidIndex(I) && Hurt[I])) ? 1 : 0;
		}
		return C;
	}

	TArray<FVector> StandSpots()
	{
		TArray<FVector> Cand;
		// the two shore rows (BuildSpots before 2026-12-15)
		for (int32 Row = 0; Row < 2; ++Row)
		{
			const double Z = 4.6 + Row * 2.1;
			for (double X = -38.0 + Row * 1.6; X <= 38.0; X += 3.2)
			{
				Cand.Add(FVector(X, 0, Z));
			}
		}
		// clusters: round the bell plaza, and round the three inland torches
		auto Ring = [&Cand](const FVector& C, double R, int32 N, double Phase)
		{
			for (int32 I = 0; I < N; ++I)
			{
				const double A = Phase + 2.0 * PI * I / N;
				Cand.Add(FVector(C.X + R * FMath::Cos(A), 0, C.Z + R * FMath::Sin(A)));
			}
		};
		Ring(Tune::BELL_POS, 4.6, 10, 0.3);
		for (int32 T = 6; T < 9; ++T)
		{
			Ring(Tune::TORCH_SPOTS[T], 2.6, 5, 0.2);
			Ring(Tune::TORCH_SPOTS[T], 5.0, 9, 0.5);
		}

		TArray<FVector> Out;
		for (const FVector& P : Cand)
		{
			bool bLit = false;
			for (const FVector& T : Tune::TORCH_SPOTS)
			{
				bLit |= FlatDist(P, T) < Tune::TORCH_LIGHT_R - 1.0f;
			}
			bool bClear = bLit && !HouseKit::InFootprint(P, 0.6f)
				&& FlatDist(P, Tune::BELL_POS) >= Tune::BELL_REACH + 0.6f      // the bell's ring is the kids'
				&& FlatDist(P, Look::DRUM_POS) >= 1.8f                          // Lolo and his drum
				&& P.X >= -40.0 && P.X <= 40.0 && P.Z >= 1.6 && P.Z <= 34.0;
			for (int32 J = 0; bClear && J < Out.Num(); ++J)
			{
				bClear = FlatDist(P, Out[J]) >= 1.4f;
			}
			if (bClear)
			{
				Out.Add(P);
			}
		}
		return Out;
	}
}
