#include "SerpentPose.h"
#include "Algo/BinarySearch.h"

// A port of the 2026-12-16 prototype (D:\BakunawaCheck\serpent\proto\pose2.py), checked there first: bends, spacing,
// twist, reach over the whole village, landing error, bone speeds and house clearance.
namespace SerpentPose
{
	namespace
	{
		const FVector UPV(0, 1, 0);

		// the body's radius along the model (Tools/serpent_rig.py's report, model units, tail tip to skull base;
		// fins and the gill frills left out)
		constexpr int32 RN = 16;
		const double RX[RN] = { -0.4998, -0.4445, -0.3892, -0.3338, -0.2785, -0.2232, -0.1679, -0.1126,
			-0.0572, -0.0019, 0.0534, 0.1087, 0.1640, 0.2194, 0.2747, 0.33 };
		const double RR[RN] = { 0.0060, 0.0067, 0.0081, 0.0101, 0.0125, 0.0153, 0.0176, 0.0215,
			0.0223, 0.0212, 0.0212, 0.0229, 0.0240, 0.0270, 0.0300, 0.033 };

		// the coils' guide: the neck from under and behind the head, leaning sideways as it drops, to the base line
		// (DEPTH), which runs a little way along the coast, U-turns toward the shore and runs back past the head
		// (between it and the village: the humps cross the view, the tail lies close enough to reach the back row)
		constexpr double NECK_Z = -34.0, NECK_BELOW = 6.0, NECK_SIDE = 16.0, NECK_LEAN = 0.8, DEPTH = -5.5;
		constexpr double RUN1 = 8.0, TURN_R = 8.0, RUN2 = 200.0;
		// ...swimming on it: humps that break the surface and run toward the tail...
		constexpr double ARCH_LAMBDA = 34.0, ARCH_A = 7.5, ARCH_V = 6.0, ARCH_IN = 12.0, ARCH_PHASE = 1.2;
		// ...and a side-to-side S that grows toward the tail
		constexpr double LAT_LAMBDA = 46.0, LAT_A0 = 1.5, LAT_A1 = 7.0, LAT_V = 7.5, LAT_GROW = 100.0;
		// the tail's last stretch lifts out of the water and flicks (a slam takes it down first, gives it back home)
		constexpr double TAIL_L = 24.0, TAIL_UP = 0.75, TAIL_W = 0.9, CURL_OFF = 0.15, CURL_BACK = 0.8;
		// a slam pulls the body taut: the humps and the S sink as the tail dives (s) and come back as it slides home (s);
		// the swim's waves make the guide half as long again as the body, and a slam slides the tail along it
		constexpr double CALM_IN = 0.4, CALM_OUT = 1.0;
		// a stretch flatter than this is level (the frames right its back up; a steeper one gets the side it levels to)
		constexpr double LEVEL = 0.8;
		// a flinch: a bump running down the body
		constexpr double RIPPLE_A = 3.0, RIPPLE_V = 45.0, RIPPLE_SIG = 6.0, RIPPLE_TAU = 1.2;
		// the swimmer: look-ahead (x the local radius, clamped) and how fast a back that rolled turns up again
		constexpr double LA_K = 1.6, LA_MIN = 1.5, LA_MAX = 7.0;
		const double RIGHT_RATE = FMath::DegreesToRadians(5.5);   // per metre: 19 deg across one 3.4 m bone
		// the slam
		constexpr double SLAM_COL_TOP = 9.0;   // the tail stands straight up out of the water at the shore to this height
		constexpr double WIND_DEG = 105.0;     // wound up: the tip leans back over the sea
		constexpr double DIVE_MAX = 60.0;
		constexpr double SLIDE_PAST = 8.0;     // the slides start/end this far past the tail tip (out of the look-ahead)
		constexpr double PLAN_MARGIN = 3.0, PLAN_STEP = 3.0;
		constexpr double MISS_MAX = 1.5;       // a route passing farther from its goal never got there

		double Smooth(double X)
		{
			X = FMath::Clamp(X, 0.0, 1.0);
			return X * X * (3.0 - 2.0 * X);
		}

		double Herm(double P0, double P1, double M0, double M1, double Dur, double T)
		{
			const double T2 = T * T, T3 = T2 * T;
			return (2 * T3 - 3 * T2 + 1) * P0 + (T3 - 2 * T2 + T) * M0 * Dur + (-2 * T3 + 3 * T2) * P1 + (T3 - T2) * M1 * Dur;
		}

		FVector Bez(const FVector& P0, const FVector& P1, const FVector& P2, const FVector& P3, double T)
		{
			const double U = 1.0 - T;
			return U * U * U * P0 + 3 * U * U * T * P1 + 3 * U * T * T * P2 + T * T * T * P3;
		}

		/** Bezier samples t = 1/(N-1) .. 1 (the first point is the previous part's last). */
		void AddBez(TArray<FVector>& Out, const FVector& P0, const FVector& P1, const FVector& P2, const FVector& P3, int32 N)
		{
			for (int32 I = 1; I < N; ++I)
			{
				Out.Add(Bez(P0, P1, P2, P3, double(I) / double(N - 1)));
			}
		}

		/** A polyline and its arc lengths. */
		struct FLine
		{
			TArray<FVector> P;
			TArray<double> L;

			void Measure()
			{
				L.SetNumUninitialized(P.Num());
				double A = 0.0;
				for (int32 I = 0; I < P.Num(); ++I)
				{
					A += I > 0 ? FVector::Dist(P[I], P[I - 1]) : 0.0;
					L[I] = A;
				}
			}

			/** The point S metres along (clamped to the ends). */
			FVector At(double S) const
			{
				if (S <= L[0])
				{
					return P[0];
				}
				if (S >= L.Last())
				{
					return P.Last();
				}
				const int32 K = FMath::Max(1, int32(Algo::LowerBound(L, S)));
				const double Seg = L[K] - L[K - 1];
				return FMath::Lerp(P[K - 1], P[K], Seg > 1e-12 ? (S - L[K - 1]) / Seg : 1.0);
			}
		};

		FLine Resample(const TArray<FVector>& Pts, double Step)
		{
			FLine In;
			In.P = Pts;
			In.Measure();
			const int32 N = FMath::Max(2, int32(In.L.Last() / Step) + 1);
			FLine Out;
			Out.P.SetNumUninitialized(N);
			for (int32 I = 0; I < N; ++I)
			{
				Out.P[I] = In.At(In.L.Last() * double(I) / double(N - 1));
			}
			Out.Measure();
			return Out;
		}

		int32 DefaultSteps() { return int32((BodyLen() + 1.0) / STEP) + 1; }

		/** The coils' guide for this head, swimming waves and all, Calm 0..1 of them (world-fixed: the head drags the
		 *  body along it). */
		FLine CoilGuide(const FIn& In, double Calm)
		{
			const double D = In.Dir >= 0.0f ? 1.0 : -1.0;
			const double St = STEP;
			const double Yb = DEPTH - SINK * (1.0 - In.Presence);
			// the neck: from under and behind the head (its top follows the head's height) down and sideways
			const FVector N0(In.Joint.X, FMath::Max(Yb + 2.0, In.Joint.Y - NECK_BELOW), NECK_Z);
			const FVector B0(D * NECK_SIDE, Yb, NECK_Z);
			const double C = FVector::Dist(N0, B0);
			const FVector Drop = (FVector(D * NECK_LEAN, 0, 0) - UPV).GetSafeNormal();
			TArray<FVector> Pts;
			Pts.Add(N0);
			AddBez(Pts, N0, N0 + Drop * 0.55 * C, B0 - FVector(D, 0, 0) * 0.55 * C, B0, FMath::Max(8, int32(C / St) * 2));
			Pts.Pop();   // the base line starts at B0
			double U0 = FVector::Dist(Pts.Last(), B0);
			for (int32 I = 1; I < Pts.Num(); ++I)
			{
				U0 += FVector::Dist(Pts[I], Pts[I - 1]);
			}
			// the base line: along the coast, a U-turn toward the shore, back
			FVector P = B0;
			FVector H(D, 0, 0);
			const double Total = RUN1 + PI * TURN_R + RUN2;
			const int32 NRun = int32(Total / St);
			for (int32 I = 0; I < NRun; ++I)
			{
				const double S = I * St;
				Pts.Add(P);
				if (S >= RUN1 && S < RUN1 + PI * TURN_R)
				{
					const double Th = -D * St / TURN_R, Cs = FMath::Cos(Th), Sn = FMath::Sin(Th);
					H = FVector(Cs * H.X + Sn * H.Z, 0, -Sn * H.X + Cs * H.Z);
				}
				P += H * St;
			}
			const int32 N = Pts.Num();
			FLine G;
			G.P.SetNumUninitialized(N);
			const double Ka = 2.0 * PI / ARCH_LAMBDA, Kl = 2.0 * PI / LAT_LAMBDA, T = In.T;
			double L = 0.0;
			for (int32 I = 0; I < N; ++I)
			{
				L += I > 0 ? FVector::Dist(Pts[I], Pts[I - 1]) : 0.0;
				const double U = L - U0;   // 0 where the neck meets the base line
				if (U <= 0.0)
				{
					G.P[I] = Pts[I];
					continue;
				}
				const FVector Tan = (Pts[FMath::Min(I + 1, N - 1)] - Pts[FMath::Max(I - 1, 0)]).GetSafeNormal();
				const FVector Side = (UPV ^ Tan).GetSafeNormal();
				const double Ramp = Smooth(U / ARCH_IN);
				const double Al = LAT_A0 + (LAT_A1 - LAT_A0) * FMath::Clamp(U / LAT_GROW, 0.0, 1.0);
				const double Lat = Calm * Ramp * Al * FMath::Sin(Kl * (U - LAT_V * T));
				const double Hv = Calm * Ramp * ARCH_A * In.Presence * FMath::Sin(Ka * (U - ARCH_V * T) + ARCH_PHASE);
				G.P[I] = Pts[I] + Side * Lat + UPV * Hv;
			}
			G.Measure();
			return G;
		}

		/** T turned toward D by at most MaxAng (unit vectors; opposite ones turn about world up). */
		FVector RotToward(const FVector& T, const FVector& D, double MaxAng)
		{
			const double Ang = FMath::Acos(FMath::Clamp(T | D, -1.0, 1.0));
			if (Ang < 1e-7)
			{
				return T;
			}
			FVector Ax = T ^ D;
			double N = Ax.Size();
			if (N < 1e-7)
			{
				Ax = T ^ (UPV ^ T);
				N = Ax.Size();
				if (N < 1e-6)
				{
					Ax = FVector(1, 0, 0);
					N = 1.0;
				}
			}
			Ax /= N;
			const double A = FMath::Min(Ang, MaxAng);
			return T * FMath::Cos(A) + (Ax ^ T) * FMath::Sin(A) + Ax * (Ax | T) * (1.0 - FMath::Cos(A));
		}

		/** The bend-limited swimmer: from the skull base along -Fwd, toward the guide, N points STEP apart; Curl 0..1
		 *  lifts the tail's last stretch out of the water. */
		TArray<FVector> Swim(const FIn& In, const FLine& G, int32 N, double Curl = 0.0)
		{
			TArray<FVector> Out;
			Out.Reserve(N);
			FVector P = In.Joint;
			FVector T = -In.Fwd.GetSafeNormal();
			Out.Add(P);
			int32 Gi = 0;
			const int32 GN = G.P.Num();
			const double Body = BodyLen();
			for (int32 I = 1; I < N; ++I)
			{
				const double S = I * STEP;
				const int32 Hi = FMath::Min(GN - 1, Gi + 40);
				int32 Best = Gi;
				double BestD = TNumericLimits<double>::Max();
				for (int32 J = Gi; J <= Hi; ++J)
				{
					const double D2 = FVector::DistSquared(G.P[J], P);
					if (D2 < BestD)
					{
						BestD = D2;
						Best = J;
					}
				}
				Gi = Best;
				const double R = Radius(float(FMath::Min(S, Body)));
				const double La = FMath::Clamp(LA_K * R, LA_MIN, LA_MAX);
				FVector Dv = G.At(G.L[Gi] + La) - P;
				const double Dl = Dv.Size();
				Dv = Dl > 1e-9 ? Dv / Dl : T;
				if (In.RippleAge >= 0.0f)
				{
					const double Age = In.RippleAge;
					const double X = (S - RIPPLE_V * Age) / RIPPLE_SIG;
					const double Tilt = -2.0 * X * FMath::Exp(-X * X) * RIPPLE_A * FMath::Exp(-Age / RIPPLE_TAU) / RIPPLE_SIG * 1.6;
					Dv = (Dv + UPV * Tilt).GetSafeNormal();
				}
				const double X = (S - (Body - TAIL_L)) / TAIL_L;
				if (Curl > 0.0 && X > 0.0)
				{
					const double Tilt = Curl * TAIL_UP * Smooth(X) * (0.55 + 0.45 * FMath::Sin(TAIL_W * In.T));
					Dv = (Dv + UPV * Tilt).GetSafeNormal();
				}
				const FVector T2 = RotToward(T, Dv, STEP / (BEND_K * R));
				P += (T + T2) * 0.5 * STEP;
				T = T2.GetSafeNormal();
				Out.Add(P);
			}
			return Out;
		}

		/** Path[Index], linear between samples, clamped. */
		FVector PathAt(const TArray<FVector>& Path, double Index)
		{
			Index = FMath::Clamp(Index, 0.0, double(Path.Num() - 1));
			const int32 I0 = FMath::Min(int32(Index), Path.Num() - 2);
			return FMath::Lerp(Path[I0], Path[I0 + 1], Index - I0);
		}

		/** Rotation-minimising frames down the body (double reflection), from the skull's up, slowly righted: a level
		 *  stretch toward its back up; a steep one toward the side that faces up once it levels out (going down: the
		 *  heading it levels out to; going up: the heading it rose from), so a reared neck reaches the water back up. */
		void Frames(const TArray<FVector>& Pts, const FVector& Fwd, TArray<FVector>& Tan, TArray<FVector>& Up)
		{
			const int32 N = Pts.Num();
			Tan.SetNumUninitialized(N);
			Up.SetNumUninitialized(N);
			for (int32 I = 0; I < N; ++I)
			{
				Tan[I] = (Pts[FMath::Min(I + 1, N - 1)] - Pts[FMath::Max(I - 1, 0)]).GetSafeNormal();
			}
			TArray<bool> bLevel;
			TArray<FVector> Prev, Next;
			bLevel.SetNumUninitialized(N);
			Prev.SetNumUninitialized(N);
			Next.SetNumUninitialized(N);
			FVector Last = FVector::ZeroVector;
			for (int32 I = 0; I < N; ++I)
			{
				const FVector Hz(Tan[I].X, 0.0, Tan[I].Z);
				bLevel[I] = Hz.Size() > LEVEL;
				Last = bLevel[I] ? Hz.GetSafeNormal() : Last;
				Prev[I] = Last;
			}
			Last = FVector::ZeroVector;
			for (int32 I = N - 1; I >= 0; --I)
			{
				Last = bLevel[I] ? Prev[I] : Last;
				Next[I] = Last;
			}
			for (int32 I = 0; I < N; ++I)
			{
				Next[I] = Next[I].IsZero() ? (Prev[I].IsZero() ? FVector(0, 0, 1) : Prev[I]) : Next[I];
				Prev[I] = Prev[I].IsZero() ? Next[I] : Prev[I];
			}
			const FVector F = Fwd.GetSafeNormal();
			FVector U = UPV - F * F.Y;
			if (U.SizeSquared() < 1e-8)
			{
				U = FVector(0, 0, 1) - F * F.Z;   // looking straight up or down: the crown faces the shore
			}
			U = (U - Tan[0] * (U | Tan[0])).GetSafeNormal();
			if (U.IsNearlyZero())
			{
				U = (Tan[0] ^ FVector(1, 0, 0)).GetSafeNormal();
			}
			Up[0] = U;
			for (int32 I = 1; I < N; ++I)
			{
				const FVector V1 = Pts[I] - Pts[I - 1];
				const double C1 = V1 | V1;
				if (C1 > 1e-12)
				{
					const FVector RL = U - (2.0 / C1) * (V1 | U) * V1;
					const FVector TL = Tan[I - 1] - (2.0 / C1) * (V1 | Tan[I - 1]) * V1;
					const FVector V2 = Tan[I] - TL;
					const double C2 = V2 | V2;
					U = C2 > 1e-12 ? RL - (2.0 / C2) * (V2 | RL) * V2 : RL;
				}
				const FVector& T = Tan[I];
				FVector W = bLevel[I] ? UPV - T * T.Y
					: UPV * FMath::Sqrt(FMath::Max(0.0, 1.0 - T.Y * T.Y)) - (T.Y < 0.0 ? Next[I] : Prev[I]) * T.Y;
				W -= T * (W | T);
				const double Wl = W.Size();
				if (Wl > 1e-6)
				{
					W /= Wl;
					const double Ang = FMath::Atan2((U ^ W) | T, U | W);
					const double Stp = FMath::Sqrt(C1) * RIGHT_RATE;
					const double A = FMath::Clamp(Ang, -Stp, Stp);
					U = U * FMath::Cos(A) + (T ^ U) * FMath::Sin(A);
				}
				U = (U - Tan[I] * (U | Tan[I])).GetSafeNormal();
				Up[I] = U;
			}
		}

		// ---------- the slam ----------

		struct FSlamPts
		{
			FVector E;        // where the tail comes out of the water at the shore
			FVector Hv;       // standing over the shore
			FVector G;        // the hit
			FVector Inland;   // horizontal, from E toward the target
			FVector Top;      // the shore column's top
		};

		FSlamPts SlamPoints(const FVector& T)
		{
			FSlamPts S;
			// out of the water on the straight line from under the head to the target: the shortest route
			const double K = FMath::Clamp((-7.6 - NECK_Z) / (T.Z - NECK_Z), 0.3, 0.95);
			S.E = FVector(T.X * K, -7.5, -7.6);
			S.Inland = FVector(T.X - S.E.X, 0, T.Z - S.E.Z).GetSafeNormal();
			S.Hv = FVector(S.E.X, 17.0, S.E.Z + 3.0);
			S.G = HitPoint(T);
			S.Top = S.E + UPV * (SLAM_COL_TOP - S.E.Y);
			return S;
		}

		FVector PlaneDir(const FVector& Inland, double Deg)
		{
			const double A = FMath::DegreesToRadians(Deg);
			return (Inland * FMath::Cos(A) + UPV * FMath::Sin(A)).GetSafeNormal();
		}

		/** Front targets: a low whip; behind the front row: down from above, clearing the roofs. */
		double StrikeDeg(const FVector& T)
		{
			return -(38.0 + 37.0 * FMath::Clamp((T.Z - 6.0) / 12.0, 0.0, 1.0));
		}

		struct FGoal
		{
			FVector P;
			FVector T;   // the direction the tail tip points at P
		};

		/** Where the tail tip is at Age (above the shore column; below it the tail slides, see Pose). */
		FGoal Goal(const FVector& Target, double Age)
		{
			const FSlamPts S = SlamPoints(Target);
			if (Age < SLAM_UP)
			{
				return { FMath::Lerp(S.Top, S.Hv, Smooth((Age - SLAM_DIP) / (SLAM_UP - SLAM_DIP))), UPV };
			}
			const FVector Wind = S.Hv + UPV * 1.5 - S.Inland * 3.0;
			if (Age < SLAM_HOVER)
			{
				const double A = Smooth((Age - SLAM_UP) / (SLAM_HOVER - SLAM_UP));
				return { FMath::Lerp(S.Hv, Wind, A), PlaneDir(S.Inland, 90.0 + (WIND_DEG - 90.0) * A) };
			}
			const double Sd = StrikeDeg(Target);
			if (Age < SLAM_HIT)
			{
				const double A = (Age - SLAM_HOVER) / (SLAM_HIT - SLAM_HOVER), A2 = A * A;   // falls like a dropped weight
				const FVector P = Bez(Wind, Wind + S.Inland * 10.0 + UPV * 2.0, S.G - PlaneDir(S.Inland, Sd) * 12.0, S.G, A2);
				return { P, PlaneDir(S.Inland, WIND_DEG + (Sd - WIND_DEG) * A2) };
			}
			if (Age < SLAM_LIE)
			{
				return { S.G, PlaneDir(S.Inland, Sd) };
			}
			const double U = Smooth((Age - SLAM_LIE) / (SLAM_BACK - SLAM_LIE));   // lifted, swung back over the roofs
			return { Bez(S.G, S.G + UPV * 12.0, S.Top + UPV * 10.0 + S.Inland * 4.0, S.Top, U), PlaneDir(S.Inland, Sd + (90.0 - Sd) * U) };
		}

		/** The coils' guide to Ub, a dive under water (deeper = longer) to E, the shore column, over to the goal, on past it. */
		FLine BranchGuide(const FLine& G0, double Ub, const FVector& GoalP, const FVector& TG, const FVector& E, double Dive)
		{
			const int32 K = FMath::Clamp(int32(Algo::LowerBound(G0.L, Ub)), 1, G0.P.Num() - 1);
			const double Seg = G0.L[K] - G0.L[K - 1];
			const double F = FMath::Clamp(Seg > 1e-9 ? (Ub - G0.L[K - 1]) / Seg : 0.0, 0.0, 1.0);
			const FVector J = FMath::Lerp(G0.P[K - 1], G0.P[K], F);
			const FVector TJ = (G0.P[K] - G0.P[K - 1]).GetSafeNormal();
			TArray<FVector> Pts;
			Pts.Reserve(K + 200);
			Pts.Append(G0.P.GetData(), K);
			Pts.Add(J);
			FVector Hz = E - J;
			Hz.Y = 0.0;
			Hz = Hz.Size() > 1e-6 ? Hz.GetSafeNormal() : TJ;
			FVector D = (J + E) * 0.5;
			D.Y = FMath::Min(J.Y, E.Y) - 1.0 - Dive;
			const double C1 = FVector::Dist(D, J), C2 = FVector::Dist(E, D);
			AddBez(Pts, J, J + TJ * 0.4 * C1, D - Hz * 0.4 * C1, D, 30);
			AddBez(Pts, D, D + Hz * 0.4 * C2, E - UPV * 0.4 * C2, E, 30);
			const FVector Top = E + UPV * (SLAM_COL_TOP - E.Y);
			const bool bInColumn = GoalP.Y <= Top.Y + 1e-6 && FMath::Abs(GoalP.X - E.X) + FMath::Abs(GoalP.Z - E.Z) < 1.0;
			const FVector ColEnd = bInColumn ? GoalP : Top;
			for (int32 I = 1; I < 20; ++I)
			{
				Pts.Add(FMath::Lerp(E, ColEnd, double(I) / 19.0));
			}
			if (!bInColumn)
			{
				const double C3 = FMath::Max(FVector::Dist(GoalP, Top), 1.0);
				AddBez(Pts, Top, Top + UPV * 0.4 * C3, GoalP - TG * 0.45 * C3, GoalP, 40);
			}
			for (int32 I = 0; I < 30; ++I)
			{
				Pts.Add(GoalP + TG * (0.5 + 14.5 * double(I) / 29.0));
			}
			return Resample(Pts, STEP);
		}

		struct FReach
		{
			double F = 99.0;          // arc length where the swimmer passes the goal, minus the body's length
			TArray<FVector> Path;
			double Miss = 0.0;
		};

		FReach ReachLen(const FIn& In, const FLine& G0, double Ub, const FVector& GoalP, const FVector& TG, const FVector& E, double Dive)
		{
			FReach R;
			const FLine Gb = BranchGuide(G0, Ub, GoalP, TG, E, Dive);
			R.Path = Swim(In, Gb, int32((BodyLen() + 40.0) / STEP));
			const FVector J = Gb.P[FMath::Min(int32(Ub / STEP), Gb.P.Num() - 1)];
			int32 IJ = 0;
			double Best = TNumericLimits<double>::Max();
			for (int32 I = 0; I < R.Path.Num(); ++I)
			{
				const double D2 = FVector::DistSquared(R.Path[I], J);
				if (D2 < Best)
				{
					Best = D2;
					IJ = I;
				}
			}
			int32 IG = IJ;
			Best = TNumericLimits<double>::Max();
			for (int32 I = IJ; I < R.Path.Num(); ++I)
			{
				const double D2 = FVector::DistSquared(R.Path[I], GoalP);
				if (D2 < Best)
				{
					Best = D2;
					IG = I;
				}
			}
			R.Miss = FMath::Sqrt(Best);
			R.F = R.Miss > MISS_MAX ? 99.0 : IG * STEP - BodyLen();   // never got there: as good as too long
			return R;
		}

		struct FDive
		{
			double Dive = 0.0;
			TArray<FVector> Path;
			double Miss = 0.0;
			bool bOk = true;
		};

		/** The hidden dive's depth that makes the tail end exactly at the goal. */
		FDive SolveDive(const FIn& In, const FLine& G0, double Ub, const FVector& GoalP, const FVector& TG, const FVector& E)
		{
			FDive Out;
			FReach R0 = ReachLen(In, G0, Ub, GoalP, TG, E, 0.0);
			if (R0.F >= 0.0)
			{
				Out.Path = MoveTemp(R0.Path);   // too long even straight under water: lands short
				Out.Miss = R0.Miss;
				Out.bOk = R0.F <= 0.3;
				return Out;
			}
			FReach RM = ReachLen(In, G0, Ub, GoalP, TG, E, DIVE_MAX);
			if (RM.F < 0.0)
			{
				Out.Dive = DIVE_MAX;
				Out.Path = MoveTemp(RM.Path);
				Out.Miss = RM.Miss;
				Out.bOk = false;
				return Out;
			}
			double Lo = 0.0, Hi = DIVE_MAX;
			Out.Path = MoveTemp(RM.Path);
			Out.Miss = RM.Miss;
			for (int32 It = 0; It < 14; ++It)
			{
				const double Mid = 0.5 * (Lo + Hi);
				FReach R = ReachLen(In, G0, Ub, GoalP, TG, E, Mid);
				if (R.F < 0.0)
				{
					Lo = Mid;
				}
				else
				{
					Hi = Mid;
					Out.Path = MoveTemp(R.Path);
					Out.Miss = R.Miss;
				}
			}
			Out.Dive = Hi;
			return Out;
		}

		struct FTip
		{
			TArray<FVector> Path0;   // the body with no slam
			double UTip = 0.0;       // where its tail tip is along the coils' guide
		};

		FTip TipState(const FIn& In, const FLine& G0, double Curl)
		{
			FTip Tip;
			Tip.Path0 = Swim(In, G0, DefaultSteps(), Curl);
			// where the tail tip is along the guide: where it would lie, not lifted
			const TArray<FVector> Flat = Curl > 0.0 ? Swim(In, G0, DefaultSteps(), 0.0) : Tip.Path0;
			const FVector TipP = Flat[FMath::Min(int32(BodyLen() / STEP), Flat.Num() - 1)];
			double Best = TNumericLimits<double>::Max();
			for (int32 I = 0; I < G0.P.Num(); ++I)
			{
				const double D2 = FVector::DistSquared(G0.P[I], TipP);
				if (D2 < Best)
				{
					Best = D2;
					Tip.UTip = G0.L[I];
				}
			}
			return Tip;
		}

		/** The latest branch point (least body moved) from which the tail reaches every goal with room to spare. */
		double LatestBranch(const FIn& In, const FLine& G0, double UTip, const TArray<FGoal>& Goals, const FVector& E)
		{
			for (double U = UTip; U >= 0.0; U -= PLAN_STEP)
			{
				bool bAll = true;
				for (const FGoal& G : Goals)
				{
					if (ReachLen(In, G0, U, G.P, G.T, E, 0.0).F > -PLAN_MARGIN)
					{
						bAll = false;
						break;
					}
				}
				if (bAll)
				{
					return U;
				}
			}
			return -1.0;
		}

		/** The branch point at Age: one even pull-in that never stops before the strike, held, then let go home. */
		double BranchAt(double Age, const FSlamPlan& Plan, double UTip)
		{
			const double UHit = Plan.UHit;
			UTip += SLIDE_PAST;
			if (Age < SLAM_HOVER)
			{
				const double UTop = FMath::Min(double(Plan.UTop), UTip + (UHit - UTip) * SLAM_DIP / SLAM_HOVER);
				const double M1 = (UTop - UTip) / SLAM_DIP, M2 = (UHit - UTop) / (SLAM_HOVER - SLAM_DIP);
				const double Mm = M1 < 0.0 && M2 < 0.0 ? 2.0 / (1.0 / M1 + 1.0 / M2) : 0.0;
				if (Age < SLAM_DIP)
				{
					return Herm(UTip, UTop, 0.0, Mm, SLAM_DIP, Age / SLAM_DIP);
				}
				return Herm(UTop, UHit, Mm, 0.0, SLAM_HOVER - SLAM_DIP, (Age - SLAM_DIP) / (SLAM_HOVER - SLAM_DIP));
			}
			if (Age < SLAM_BACK)
			{
				return UHit;
			}
			return UHit + (UTip - UHit) * Smooth((Age - SLAM_BACK) / (SLAM_END - SLAM_BACK));
		}
	}

	float Radius(float S)
	{
		const double X = MODEL_SKULL - double(S) / Scale();
		if (X <= RX[0])
		{
			return float(RR[0] * Scale());
		}
		for (int32 I = 1; I < RN; ++I)
		{
			if (X <= RX[I])
			{
				const double F = (X - RX[I - 1]) / (RX[I] - RX[I - 1]);
				return float(FMath::Lerp(RR[I - 1], RR[I], F) * Scale());
			}
		}
		return float(RR[RN - 1] * Scale());
	}

	TArray<float> DefaultBoneS()
	{
		TArray<float> S;
		for (int32 I = 0; I <= SPINE_N; ++I)
		{
			S.Add(BodyLen() * float(I) / float(SPINE_N));
		}
		return S;
	}

	FVector HeadJoint(float Rise, float T, float Lunge, float Flinch)
	{
		const float Sway = 1.0f - 0.6f * Lunge;   // leaning in to strike, it holds steadier
		return FVector(SWAY_X * FMath::Sin(SWAY_W * T) * Sway,
			FMath::Lerp(-18.0f, HEAD_Y, Rise) + FMath::Sin(T * 1.3f) * 0.8f + Flinch * 3.5f + Lunge * LUNGE_Y,
			-42.0f + SWAY_Z * FMath::Sin(SWAY_W * T + 1.3f) * Sway + Flinch * 5.0f + Lunge * LUNGE_Z);
	}

	float HitGlow(float Age)
	{
		return Age < 0.0f || Age >= HIT_GLOW ? 0.0f : 1.0f - Age / HIT_GLOW;
	}

	bool HitFlashes(float HitAge)
	{
		return HitAge < 0.0f || HitAge >= HIT_GAP;
	}

	FVector HitPoint(const FVector& Target)
	{
		return FVector(Target.X, 0.9, Target.Z);
	}

	void Pose(const TArray<float>& BoneS, const FIn& In, FOut& Out)
	{
		// a slam pulls the body taut, and lets it go once the tail is home (PlanSlam plans on the taut body)
		double Calm = 1.0;
		if (In.bSlam)
		{
			const double A = In.SlamAge;
			Calm = A < SLAM_BACK ? 1.0 - Smooth(A / CALM_IN) : Smooth((A - (SLAM_END - CALM_OUT)) / CALM_OUT);
		}
		const FLine G0 = CoilGuide(In, Calm);
		Out.SlamBranch = -1.0f;
		Out.SlamMiss = 0.0f;
		Out.bReach = true;
		// the tail flicks while it swims; a slam first takes it down under water and gives it back once home
		double Curl = In.Presence;
		if (In.bSlam)
		{
			const double A = In.SlamAge;
			Curl *= A < SLAM_BACK ? 1.0 - Smooth(A / CURL_OFF) : Smooth((A - (SLAM_END - CURL_BACK)) / CURL_BACK);
		}
		TArray<FVector> Path;
		if (In.bSlam)
		{
			FTip Tip = TipState(In, G0, Curl);
			const FSlamPts SP = SlamPoints(In.Slam.Target);
			const double Age = In.SlamAge;
			if (!In.Slam.bValid)
			{
				Out.bReach = false;
				Path = MoveTemp(Tip.Path0);
			}
			else
			{
				const double Ub = BranchAt(Age, In.Slam, Tip.UTip);
				Out.SlamBranch = float(Ub);
				if (Age < SLAM_DIP || Age >= SLAM_BACK)
				{
					// below the column top: no exact goal, the tail slides along its route; the dive is the one the
					// tracking starts (or ends) with, so the hand-over is seamless
					const double Ref = Age < SLAM_DIP ? BranchAt(SLAM_DIP, In.Slam, Tip.UTip) : double(In.Slam.UHit);
					const FDive D = SolveDive(In, G0, Ref, SP.Top, UPV, SP.E);
					if (Ub < Tip.UTip + SLIDE_PAST - 1e-6)
					{
						Path = Swim(In, BranchGuide(G0, Ub, SP.Top, UPV, SP.E, D.Dive), DefaultSteps(), Curl);
					}
					else
					{
						Path = MoveTemp(Tip.Path0);
					}
				}
				else
				{
					const FGoal G = Goal(In.Slam.Target, Age);
					FDive D = SolveDive(In, G0, Ub, G.P, G.T, SP.E);
					Path = MoveTemp(D.Path);
					Out.SlamMiss = float(D.Miss);
					Out.bReach = D.bOk;
				}
			}
		}
		else
		{
			Path = Swim(In, G0, DefaultSteps(), Curl);
		}

		const double Body = BodyLen();
		const int32 NF = int32(Body / FINE_STEP + 1e-6) + 1;
		Out.Fine.SetNumUninitialized(NF);
		for (int32 I = 0; I < NF; ++I)
		{
			Out.Fine[I] = PathAt(Path, I * double(FINE_STEP) / STEP);
		}
		TArray<FVector> FTan, FUp;
		Frames(Out.Fine, In.Fwd, FTan, FUp);

		const int32 NB = BoneS.Num();
		Out.P.SetNumUninitialized(NB);
		Out.Tan.SetNumUninitialized(NB);
		Out.Up.SetNumUninitialized(NB);
		for (int32 B = 0; B < NB; ++B)
		{
			Out.P[B] = PathAt(Path, BoneS[B] / STEP);
			const double Fi = BoneS[B] / FINE_STEP;
			const FVector T = PathAt(FTan, Fi).GetSafeNormal();
			const FVector U = PathAt(FUp, Fi);
			Out.Tan[B] = T;
			Out.Up[B] = (U - T * (U | T)).GetSafeNormal();
		}
	}

	FSlamPlan PlanSlam(const FIn& In, const FVector& Target)
	{
		FSlamPlan Plan;
		Plan.Target = FVector(Target.X, 0.0, Target.Z);
		const FLine G0 = CoilGuide(In, 0.0);   // the body taut, as it is through the strike
		const FTip Tip = TipState(In, G0, In.Presence);
		const FSlamPts SP = SlamPoints(Plan.Target);
		static const double PlanAges[] = { SLAM_UP - 1e-3, SLAM_HOVER - 1e-3, 1.5, 1.6, 1.7, SLAM_HIT, 2.45, 2.6, SLAM_BACK - 1e-3 };
		TArray<FGoal> Goals;
		for (double A : PlanAges)
		{
			Goals.Add(Goal(Plan.Target, A));
		}
		const double UHit = LatestBranch(In, G0, Tip.UTip, Goals, SP.E);
		if (UHit < 0.0)
		{
			return Plan;
		}
		// ...and the branch the pull-in passes at the end of the dive must already carry the tail up to the hover
		const double UTop = LatestBranch(In, G0, Tip.UTip,
			{ Goal(Plan.Target, SLAM_DIP), Goal(Plan.Target, 0.5 * (SLAM_DIP + SLAM_UP)), Goal(Plan.Target, SLAM_UP - 1e-3) }, SP.E);
		Plan.bValid = true;
		Plan.UHit = float(UHit);
		Plan.UTop = float(UTop < 0.0 ? UHit : FMath::Max(UTop, UHit));
		return Plan;
	}

	FVector Reachable(const FIn& In, const FVector& Target)
	{
		const FVector T(Target.X, 0.0, Target.Z);
		if (PlanSlam(In, T).bValid)
		{
			return T;
		}
		// toward the sea: the shore straight in front of it (inside the village's width)
		FVector Lo(FMath::Clamp(T.X, -36.0, 36.0), 0.0, FMath::Min(T.Z, 0.0));
		if (!PlanSlam(In, Lo).bValid)
		{
			return Lo;
		}
		FVector Hi = T;
		for (int32 It = 0; It < 8; ++It)
		{
			const FVector Mid = (Lo + Hi) * 0.5;
			(PlanSlam(In, Mid).bValid ? Lo : Hi) = Mid;
		}
		return Lo;
	}

	float MinBendRatio(const FOut& Out)
	{
		double Worst = 99.0;
		const TArray<FVector>& F = Out.Fine;
		for (int32 I = 2; I + 2 < F.Num(); ++I)
		{
			const FVector A = F[I - 2], B = F[I], C = F[I + 2];
			const double Cr = ((B - A) ^ (C - A)).Size();
			if (Cr < 1e-9)
			{
				continue;
			}
			const double R = FVector::Dist(A, B) * FVector::Dist(B, C) * FVector::Dist(A, C) / (2.0 * Cr);
			Worst = FMath::Min(Worst, R / Radius(I * FINE_STEP));
		}
		return float(Worst);
	}

	float MaxSpacingError(const FOut& Out)
	{
		double Worst = 0.0;
		for (int32 I = 1; I < Out.Fine.Num(); ++I)
		{
			Worst = FMath::Max(Worst, FMath::Abs(FVector::Dist(Out.Fine[I], Out.Fine[I - 1]) - FINE_STEP) / FINE_STEP);
		}
		return float(Worst);
	}

	FVector TurnToward(const FVector& Cur, const FVector& Want, float MaxRadPerSec, float Dt)
	{
		const FVector C = Cur.GetSafeNormal(), W = Want.GetSafeNormal();
		const double Max = double(MaxRadPerSec) * Dt;
		if (FMath::Acos(FMath::Clamp(C | W, -1.0, 1.0)) <= Max)
		{
			return W;
		}
		// a long neck swings its head round (yaw) and nods it (pitch): from the moon behind it to the village the
		// shortest arc would flip it over its back or down through the sea. Yaw 0 looks out to sea (-z), +90 along +x.
		const double Pc = FMath::Asin(FMath::Clamp(C.Y, -1.0, 1.0)), Pw = FMath::Asin(FMath::Clamp(W.Y, -1.0, 1.0));
		const bool bCFlat = FMath::Abs(C.Y) < 0.999, bWFlat = FMath::Abs(W.Y) < 0.999;
		double Yw = FMath::Atan2(W.X, -W.Z);
		double Yc = bCFlat ? FMath::Atan2(C.X, -C.Z) : Yw;
		Yw = bWFlat ? Yw : Yc;
		double DY = FMath::UnwindRadians(Yw - Yc);
		if (FMath::Abs(DY) > PI - 1e-3)
		{
			DY = (W.X >= 0.0 ? 1.0 : -1.0) * FMath::Abs(DY);   // straight behind: round by the target's side
		}
		const double DP = Pw - Pc;
		// the step's true angle is at most its length in (yaw, pitch): a yaw step is shortened by cos(pitch)
		const double Len = FMath::Sqrt(DY * DY + DP * DP);
		const double K = Len > Max ? Max / Len : 1.0;
		const double Y = Yc + DY * K, P = Pc + DP * K;
		return FVector(FMath::Sin(Y) * FMath::Cos(P), FMath::Sin(P), -FMath::Cos(Y) * FMath::Cos(P));
	}

	void ShootTongue(FTransform (&B)[3], const FVector& ForkLocal, const FVector& Target, int32 Axis, float Out01)
	{
		if (Out01 <= 0.0f)
		{
			return;
		}
		const FVector Root = B[0].GetLocation();
		const FVector A = B[1].GetLocation() - Root;                 // the root segment (rigid)
		const FVector M = B[2].GetLocation() - B[1].GetLocation();   // the middle (stretches)
		const FVector AF = A + B[2].GetRotation().RotateVector(ForkLocal);   // + the fork (rigid)
		const FVector ToT = Target - Root;
		// the stretch that puts the fork tip at the target's distance: |AF + S M| = |ToT|
		const double Qa = M.SizeSquared(), Qb = 2.0 * (AF | M), Qc = AF.SizeSquared() - ToT.SizeSquared();
		const double Disc = Qb * Qb - 4.0 * Qa * Qc;
		const double SFull = Qa > 1e-12 && Disc >= 0.0 ? FMath::Max(1.0, (-Qb + FMath::Sqrt(Disc)) / (2.0 * Qa)) : 1.0;
		// the first fifth turns it (at its rest length) from the jaw to the target, the rest shoots it along that line:
		// stretching while still turning would whip the tip down through the sea
		const float W = FMath::SmoothStep(0.0f, 1.0f, FMath::Min(1.0f, Out01 / 0.2f));
		const double S = 1.0 + (SFull - 1.0) * FMath::Clamp((Out01 - 0.2f) / 0.8f, 0.0f, 1.0f);
		const FQuat Aim = FQuat::Slerp(FQuat::Identity, FQuat::FindBetweenVectors(AF + M * S, ToT), W);
		const double Thin = FMath::Clamp(1.0 / FMath::Sqrt(S), 0.5, 1.0);   // a stretched tongue thins out
		FVector S1 = B[1].GetScale3D();
		for (int32 K = 0; K < 3; ++K)
		{
			S1[K] *= K == Axis ? S : Thin;
		}
		const FVector P1 = Root + Aim.RotateVector(A);
		B[0] = FTransform(Aim * B[0].GetRotation(), Root, B[0].GetScale3D());
		B[1] = FTransform(Aim * B[1].GetRotation(), P1, S1);
		B[2] = FTransform(Aim * B[2].GetRotation(), P1 + Aim.RotateVector(M) * S, B[2].GetScale3D());
	}
}
