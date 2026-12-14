#include "HouseKit.h"
#include "Look.h"
#include "Tune.h"

namespace HouseKit
{
	namespace
	{
		// Measured in the -meshgallery shots (Saved/Shots/mw*.jpg: which yaw shows the door to the sea;
		// df.jpg: the door face straight on, 14 m back, the door's offset from the pivot read off the screen).
		// Bounds are the mesh's local bounding box (cm, from Saved/scratch/probe.py). One scale for every house so
		// the doors match: 2.25 m at scale 1, 1.8 m at 0.8, a head above the 1.6 m kids who bang at them.
		constexpr float SCALE = 0.8f;
		struct FRaw
		{
			const TCHAR* Path;
			float YawDeg;
			FVector2D Min, Max;   // local bounds, cm (X, Y)
			float Top;            // local bounds max Z, cm
			float DoorX1;         // door offset along Godot x at scale 1, metres (df.jpg: right of centre = -x)
		};
		const FRaw RAW[Count] = {
			{ Look::HouseSmall, 90.0f, { -260, -404 }, { 267, 398 }, 702, 0.0f },     // gable door, centred
			{ Look::HouseBaker, 90.0f, { -475, -496 }, { 475, 496 }, 886, -1.63f },   // gable door, right of the window
			{ Look::HouseLarge, 180.0f, { -711, -508 }, { 454, 508 }, 1084, -1.30f }, // long side, up the stone stairs
			{ Look::HouseTavern, 90.0f, { -457, -543 }, { 464, 536 }, 890, -0.20f },  // arched door under the gable
			{ Look::HouseWitch, 180.0f, { -377, -410 }, { 377, 410 }, 1126, -1.02f }, // the narrow tower house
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
		// row 1 (x -34..34) then row 2: no two neighbours alike, the tall witch house once at the back centre
		static constexpr int32 PATTERN[12] = { Baker, Small, Large, Tavern, Small, Baker,
			Tavern, Small, Witch, Baker, Large, Small };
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
}
