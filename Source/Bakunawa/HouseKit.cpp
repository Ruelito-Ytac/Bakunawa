#include "HouseKit.h"
#include "Look.h"
#include "Tune.h"

namespace HouseKit
{
	namespace
	{
		// Measured by Tools/make_assets.py step "tripo" (Saved/Logs/BakunawaAssets.log): each model is 100 cm tall,
		// centred on its pivot, its ladder on local +Y (yaw -90 turns it to the sea, +Unreal X); the ladder foot is the
		// centroid of the lowest vertices on that side. One scale for every house: 7.2 m to the ridge puts the floor
		// ~1.8 m up on its stilts and the door ~1.8 m tall, a head above the 1.6 m kids who bang at the ladder.
		constexpr float SCALE = 7.2f;
		struct FRaw
		{
			const TCHAR* Path;
			float YawDeg;
			FVector2D Min, Max;   // local bounds, cm (X, Y)
			float Top;            // local bounds max Z, cm
			float DoorX1;         // ladder foot along Godot x at scale 1, metres (= -local X / 100 at yaw -90)
		};
		const FRaw RAW[Count] = {
			{ Look::KuboA, -90.0f, { -47.8f, -49.7f }, { 47.8f, 49.7f }, 100.0f, -0.105f },   // gable front, ladder right of the door
			{ Look::KuboB, -90.0f, { -47.3f, -48.9f }, { 47.3f, 48.9f }, 100.0f, -0.097f },   // open doorway, ladder right
			{ Look::KuboC, -90.0f, { -45.8f, -49.3f }, { 45.8f, 49.3f }, 100.0f, 0.010f },    // arched door, ladder centred
			{ Look::KuboD, -90.0f, { -46.0f, -41.0f }, { 46.0f, 41.0f }, 100.0f, 0.092f },    // long side, ladder left
		};

		// local cm -> Godot metres for an Unreal yaw: Unreal X = -Godot z, Unreal Y = Godot x
		FVector2D LocalToG(const FVector2D& L, float YawDeg)
		{
			const float R = FMath::DegreesToRadians(YawDeg);
			const float C = FMath::RoundToFloat(FMath::Cos(R)), S = FMath::RoundToFloat(FMath::Sin(R));
			const float UX = L.X * C - L.Y * S, UY = L.X * S + L.Y * C;
			return FVector2D(UY, -UX) / 100.0f;
		}

		TArray<FModel> Build()
		{
			TArray<FModel> Out;
			for (const FRaw& R : RAW)
			{
				FVector2D Lo(BIG_NUMBER, BIG_NUMBER), Hi(-BIG_NUMBER, -BIG_NUMBER);
				for (const FVector2D& Corner : { R.Min, R.Max, FVector2D(R.Min.X, R.Max.Y), FVector2D(R.Max.X, R.Min.Y) })
				{
					const FVector2D G = LocalToG(Corner, R.YawDeg) * SCALE;
					Lo = FVector2D(FMath::Min(Lo.X, G.X), FMath::Min(Lo.Y, G.Y));
					Hi = FVector2D(FMath::Max(Hi.X, G.X), FMath::Max(Hi.Y, G.Y));
				}
				FModel M;
				M.Path = R.Path;
				M.YawDeg = R.YawDeg;
				M.Scale = SCALE;
				M.Half = (Hi - Lo) * 0.5f;
				M.DoorX = R.DoorX1 * SCALE;
				M.Height = R.Top / 100.0f * SCALE;
				const FVector2D Mid = (Hi + Lo) * 0.5f;   // footprint centre relative to the pivot
				M.PivotG = FVector(-Mid.X, 0.0f, -Mid.Y);
				// a lantern post just in front of the front wall, beside the door on the side with more wall
				M.LanternG = FVector(M.DoorX + (M.DoorX <= 0.0f ? 1.4f : -1.4f), 0.0f, -M.Half.Y - 0.5f);
				Out.Add(M);
			}
			return Out;
		}
	}

	const FModel& Model(int32 M)
	{
		static const TArray<FModel> Models = Build();
		return Models[FMath::Clamp(M, 0, Count - 1)];
	}

	FPlaced Place(int32 Spot)
	{
		// row 1 (x -34..34) then row 2: no two neighbours alike, every model three times
		static constexpr int32 PATTERN[12] = { KuboA, KuboB, KuboD, KuboC, KuboA, KuboB,
			KuboC, KuboD, KuboA, KuboB, KuboD, KuboC };
		const int32 I = FMath::Clamp(Spot, 0, 11);
		const FVector2D S = Tune::HOUSE_SPOTS[I];
		const FModel& M = Model(PATTERN[I]);
		FPlaced H;
		H.Model = PATTERN[I];
		H.Half = M.Half;
		H.Centre = FVector(S.X, 0.0, S.Y - 1.8 + M.Half.Y);
		H.Door = FVector(S.X + M.DoorX, 0.0, S.Y - 3.0);
		return H;
	}

	FVector LanternAt(int32 Spot)
	{
		const FPlaced P = Place(Spot);
		return P.Centre + Model(P.Model).LanternG;
	}

	namespace
	{
		constexpr float CORNER_OUT = 0.15f;   // corners sit this far beyond the grown footprint

		struct FRect
		{
			FVector2D Lo, Hi;   // ground plane: X = Godot x, Y = Godot z
			bool Contains(const FVector2D& P) const { return P.X > Lo.X && P.X < Hi.X && P.Y > Lo.Y && P.Y < Hi.Y; }
			double Dist(const FVector2D& P) const
			{
				const double DX = FMath::Max3(Lo.X - P.X, 0.0, P.X - Hi.X), DY = FMath::Max3(Lo.Y - P.Y, 0.0, P.Y - Hi.Y);
				return FMath::Sqrt(DX * DX + DY * DY);
			}
		};

		// entry t of segment A->B into the open rectangle, when it passes through its inside
		bool SegHit(const FVector2D& A, const FVector2D& B, const FRect& R, double& TIn)
		{
			double T0 = 0.0, T1 = 1.0;
			const FVector2D D = B - A;
			for (int32 Ax = 0; Ax < 2; ++Ax)
			{
				const double P = Ax ? A.Y : A.X, V = Ax ? D.Y : D.X, Lo = Ax ? R.Lo.Y : R.Lo.X, Hi = Ax ? R.Hi.Y : R.Hi.X;
				if (FMath::Abs(V) < 1e-9)
				{
					if (P <= Lo || P >= Hi)
					{
						return false;
					}
					continue;
				}
				double Ta = (Lo - P) / V, Tb = (Hi - P) / V;
				if (Ta > Tb)
				{
					Swap(Ta, Tb);
				}
				T0 = FMath::Max(T0, Ta);
				T1 = FMath::Min(T1, Tb);
			}
			TIn = T0;
			return T1 - T0 > 1e-6;
		}

		// each house grown by Margin, shrunk where needed so the target (To) stays outside it
		FRect Grown(int32 Spot, float Margin, const FVector2D& To)
		{
			const FPlaced H = Place(Spot);
			const FRect Bare{ FVector2D(H.Centre.X, H.Centre.Z) - H.Half, FVector2D(H.Centre.X, H.Centre.Z) + H.Half };
			const double M = FMath::Clamp(Bare.Dist(To) - 0.05, 0.0, double(Margin));
			return FRect{ Bare.Lo - FVector2D(M, M), Bare.Hi + FVector2D(M, M) };
		}

		FVector DetourDepth(const FVector& From, const FVector& To, float Margin, int32 Depth)
		{
			const FVector2D F(From.X, From.Z), T(To.X, To.Z);
			FRect Rects[12];
			for (int32 I = 0; I < 12; ++I)
			{
				Rects[I] = Grown(I, Margin, T);
				if (Rects[I].Contains(F))
				{
					// already inside: out through the nearest side
					const FRect& R = Rects[I];
					const double L = F.X - R.Lo.X, Rt = R.Hi.X - F.X, B = F.Y - R.Lo.Y, Tp = R.Hi.Y - F.Y;
					const double Min = FMath::Min(FMath::Min(L, Rt), FMath::Min(B, Tp));
					FVector2D Out = F;
					if (Min == L) { Out.X = R.Lo.X - CORNER_OUT; }
					else if (Min == Rt) { Out.X = R.Hi.X + CORNER_OUT; }
					else if (Min == B) { Out.Y = R.Lo.Y - CORNER_OUT; }
					else { Out.Y = R.Hi.Y + CORNER_OUT; }
					return FVector(Out.X, To.Y, Out.Y);
				}
			}
			// the first house on the way
			int32 First = -1;
			double FirstT = 2.0;
			for (int32 I = 0; I < 12; ++I)
			{
				double TIn;
				if (SegHit(F, T, Rects[I], TIn) && TIn < FirstT)
				{
					First = I;
					FirstT = TIn;
				}
			}
			if (First < 0)
			{
				return To;
			}
			// round it the shortest way: a path over From, its four corners and To (an edge where nothing of the
			// house is crossed); head for the first corner of that path, which stays the same as you walk it
			const FRect& R = Rects[First];
			const FVector2D Lo = R.Lo - FVector2D(CORNER_OUT, CORNER_OUT), Hi = R.Hi + FVector2D(CORNER_OUT, CORNER_OUT);
			const FVector2D N[6] = { F, Lo, FVector2D(Lo.X, Hi.Y), Hi, FVector2D(Hi.X, Lo.Y), T };
			bool Used[6] = {};
			double Cost[6];
			int32 Hop[6];   // first corner on the way from F
			for (int32 I = 0; I < 6; ++I)
			{
				Cost[I] = TNumericLimits<double>::Max();
				Hop[I] = -1;
			}
			Cost[0] = 0.0;
			for (int32 I = 1; I < 5; ++I)
			{
				Used[I] = FVector2D::Distance(F, N[I]) < 0.05;   // standing on it: not a place to go
			}
			for (int32 Round = 0; Round < 6; ++Round)
			{
				int32 U = -1;
				for (int32 I = 0; I < 6; ++I)
				{
					if (!Used[I] && Cost[I] < TNumericLimits<double>::Max() && (U < 0 || Cost[I] < Cost[U]))
					{
						U = I;
					}
				}
				if (U < 0 || U == 5)
				{
					break;
				}
				Used[U] = true;
				for (int32 V = 1; V < 6; ++V)
				{
					double TIn;
					if (!Used[V] && !SegHit(N[U], N[V], R, TIn))
					{
						const double C = Cost[U] + FVector2D::Distance(N[U], N[V]);
						if (C < Cost[V])
						{
							Cost[V] = C;
							Hop[V] = U == 0 ? V : Hop[U];
						}
					}
				}
			}
			const FVector2D Best = Hop[5] > 0 ? N[Hop[5]] : T;
			const FVector Corner(Best.X, To.Y, Best.Y);
			// another house between here and that corner: go round that one first
			if (Depth < 3)
			{
				for (int32 I = 0; I < 12; ++I)
				{
					double TIn;
					if (I != First && SegHit(F, Best, Grown(I, Margin, Best), TIn))
					{
						return DetourDepth(From, Corner, Margin, Depth + 1);
					}
				}
			}
			return Corner;
		}
	}

	FVector Detour(const FVector& From, const FVector& To, float Margin)
	{
		return DetourDepth(From, To, Margin, 0);
	}

	bool InFootprint(const FVector& P, float Margin)
	{
		for (int32 I = 0; I < 12; ++I)
		{
			const FPlaced H = Place(I);
			if (FMath::Abs(P.X - H.Centre.X) <= H.Half.X + Margin && FMath::Abs(P.Z - H.Centre.Z) <= H.Half.Y + Margin)
			{
				return true;
			}
		}
		return false;
	}

	FVector OutOf(const FVector& P, float Margin)
	{
		// the village a bot may be sent into (EscapePoint's own limits): no way out behind the back row or past the ends
		constexpr double BACK_Z = 34.0, END_X = 40.0;
		FVector2D Q(P.X, P.Z);
		for (int32 Pass = 0; Pass < 4; ++Pass)
		{
			bool bMoved = false;
			for (int32 I = 0; I < 12; ++I)
			{
				const FPlaced H = Place(I);
				const FVector2D C(H.Centre.X, H.Centre.Z), M(Margin, Margin);
				const FRect R{ C - H.Half - M, C + H.Half + M };
				if (!R.Contains(Q))
				{
					continue;
				}
				const double SideZ = FMath::Min(Q.Y, BACK_Z);   // out a side, back inside the village
				const FVector2D Exits[4] = { FVector2D(R.Lo.X - CORNER_OUT, SideZ), FVector2D(R.Hi.X + CORNER_OUT, SideZ),
					FVector2D(Q.X, R.Lo.Y - CORNER_OUT), FVector2D(Q.X, R.Hi.Y + CORNER_OUT) };
				int32 Best = -1;
				for (int32 E = 0; E < 4; ++E)
				{
					const bool bInVillage = Exits[E].Y <= BACK_Z && FMath::Abs(Exits[E].X) <= END_X;
					if (bInVillage && (Best < 0 || FVector2D::Distance(Q, Exits[E]) < FVector2D::Distance(Q, Exits[Best])))
					{
						Best = E;
					}
				}
				Q = Exits[Best < 0 ? 2 : Best];   // the front is always in the village
				bMoved = true;
			}
			if (!bMoved)
			{
				break;
			}
		}
		return FVector(Q.X, P.Y, Q.Y);
	}
}
