#include "Dressing.h"
#include "HouseKit.h"
#include "Look.h"
#include "Tune.h"
#include "Math/RandomStream.h"

namespace Dressing
{
	const FKindInfo& Info(int32 Kind)
	{
		//                        path              size   byH    radius shadow
		static const FKindInfo Infos[Count] = {
			/* GrassTall  */ { Look::GrassTall,  0.7f,  true,  0.2f,  false },
			/* GrassA     */ { Look::GrassA,     0.45f, true,  0.2f,  false },
			/* GrassB     */ { Look::GrassB,     0.4f,  true,  0.2f,  false },
			/* Leafy      */ { Look::Leafy,      1.1f,  true,  0.5f,  true },
			/* Fern       */ { Look::Fern,       0.7f,  true,  0.4f,  true },
			/* Plant      */ { Look::Plant,      0.8f,  true,  0.5f,  true },
			/* Bush1      */ { Look::Bush1,      1.2f,  true,  0.8f,  true },
			/* Bush2      */ { Look::Bush2,      1.0f,  true,  0.7f,  true },
			/* Flowers1   */ { Look::Flowers1,   0.35f, true,  0.2f,  false },
			/* Flowers2   */ { Look::Flowers2,   0.35f, true,  0.2f,  false },
			/* Tree1      */ { Look::Tree1,      7.0f,  true,  1.2f,  true },
			/* Tree2      */ { Look::Tree2,      6.5f,  true,  1.2f,  true },
			/* Tree4      */ { Look::Tree4,      6.0f,  true,  1.2f,  true },
			/* Broadleaf1 */ { Look::Broadleaf1, 8.0f,  true,  1.5f,  true },
			/* Broadleaf2 */ { Look::Broadleaf2, 8.0f,  true,  1.5f,  true },
			/* Rowboat    */ { Look::Rowboat,    3.4f,  false, 1.7f,  true },
			/* Paddle     */ { Look::Paddle,     1.8f,  false, 0.4f,  true },
			/* Basket1    */ { Look::Basket1,    0.45f, true,  0.35f, true },
			/* Basket2    */ { Look::Basket2,    0.5f,  true,  0.35f, true },
			/* Basket3    */ { Look::Basket3,    0.35f, true,  0.35f, true },
			/* Fish       */ { Look::Fish,       0.4f,  false, 0.2f,  true },
			/* Bucket     */ { Look::Bucket,     0.4f,  true,  0.3f,  true },
			/* Crate      */ { Look::Crate,      0.5f,  true,  0.45f, true },
			/* Barrel     */ { Look::Barrel,     0.9f,  true,  0.4f,  true },
			/* Sack       */ { Look::Sack,       0.55f, true,  0.35f, true },
			/* BigPot     */ { Look::BigPot,     0.6f,  true,  0.45f, true },
			/* Firepit    */ { Look::Firepit,    1.3f,  false, 0.7f,  true },
			/* Woodpile   */ { Look::Woodpile,   0.9f,  false, 0.5f,  true },
			/* Log        */ { Look::Log,        2.0f,  false, 1.0f,  true },
			/* Coconut    */ { Look::Coconut,    0.2f,  false, 0.15f, true },
		};
		return Infos[Kind];
	}

	const TArray<FLandmark>& Landmarks()
	{
		// windmill: yaw -90 as in the pack's Overview map, which turns its wings (local +Y) to the sea; KeepR covers
		// the tower and the 5 m wings. Woodmill: its ramp toward the beach and the village.
		static const TArray<FLandmark> L = {
			{ Look::Mill, FVector(-20.0, 0.0, 56.0), -90.0f, 9.0f },
			{ Look::Woodmill, FVector(60.0, 0.0, 20.0), 135.0f, 8.0f } };
		return L;
	}

	bool IsClear(const FVector& P, float R)
	{
		if (HouseKit::InFootprint(P, R))   // the pack houses (HouseKit.h)
		{
			return false;
		}
		for (const FLandmark& L : Landmarks())
		{
			if (FVector2D(P.X - L.PosG.X, P.Z - L.PosG.Z).Size() < L.KeepR + R)
			{
				return false;
			}
		}
		for (int32 I = 0; I < UE_ARRAY_COUNT(Tune::HOUSE_SPOTS); ++I)
		{
			// the door disc (WAKE_R around the door point in front of the house)
			const FVector Door = HouseKit::Place(I).Door;
			if (FVector2D(P.X - Door.X, P.Z - Door.Z).Size() < Tune::WAKE_R + R)
			{
				return false;
			}
		}
		for (const FVector& T : Tune::TORCH_SPOTS)
		{
			if (FlatDist(P, T) < Tune::TORCH_USE_R + R)
			{
				return false;
			}
		}
		if (FlatDist(P, Tune::BELL_POS) < 3.0f + R || FlatDist(P, FVector(0, 0, 10.2)) < 2.6f + R)   // bell; drum + Lolo
		{
			return false;
		}
		for (float D : Tune::DOCK_XS)
		{
			const float Dx = FMath::Abs(P.X - D);
			if (Dx < 2.2f + R && P.Z < 3.0f + R && P.Z > -11.5f - R)       // walkway + its landing on the beach
			{
				return false;
			}
			if (Dx < 5.0f + R && P.Z < -11.5f + R && P.Z > -19.5f - R)     // platform
			{
				return false;
			}
		}
		// the villagers' banging rows (z 4.6 and 6.7, x -38..38) and the kids' start
		if (FMath::Abs(P.X) < 40.0f + R && P.Z > 3.6f - R && P.Z < 7.7f + R)
		{
			return false;
		}
		return true;
	}

	namespace
	{
		struct FBuilder
		{
			FRandomStream R{ 20261213 };
			TArray<FDressItem> Items;

			bool Try(int32 Kind, const FVector& P, float Scale, float Yaw = -1.0f)
			{
				if (!IsClear(P, FMath::Max(0.3f, Info(Kind).Radius * Scale)))
				{
					return false;
				}
				// trees (no collision) stay where the follow camera can never be, or leaves fill the screen
				const float Tall = Info(Kind).SizeM * Scale;
				if (Info(Kind).bByHeight && Tall >= 3.0f)
				{
					const float Canopy = 0.45f * Tall;
					if (FMath::Abs(P.X) < CAMERA_SIDE_X + Canopy && P.Z < CAMERA_BACK_Z + Canopy)
					{
						return false;
					}
				}
				Items.Add({ Kind, P, Yaw < 0.0f ? float(R.FRandRange(0.0f, 360.0f)) : Yaw, Scale });
				return true;
			}

			int32 Pick(std::initializer_list<int32> Kinds)
			{
				return *(Kinds.begin() + R.RandRange(0, int32(Kinds.size()) - 1));
			}

			FVector In(float X0, float X1, float Z0, float Z1)
			{
				return FVector(R.FRandRange(X0, X1), 0, R.FRandRange(Z0, Z1));
			}
		};

		// painted grass patches between the houses come from a noise texture; this is a stand-in with the same feel
		bool GrassPatch(const FVector& P)
		{
			return FMath::PerlinNoise2D(FVector2D(P.X / 9.0f + 3.1f, P.Z / 9.0f + 7.7f)) > 0.18f;
		}
	}

	TArray<FDressItem> Layout()
	{
		FBuilder B;
		const auto Trees = { int32(Tree1), int32(Tree2), int32(Tree4), int32(Broadleaf1), int32(Broadleaf2) };
		const auto Plants = { int32(Leafy), int32(Fern), int32(Plant), int32(Bush1), int32(Bush2), int32(Flowers1), int32(Flowers2) };
		const auto Grass = { int32(GrassTall), int32(GrassA), int32(GrassB) };
		const auto Clutter = { int32(Basket1), int32(Basket2), int32(Basket3), int32(Bucket), int32(Crate), int32(Barrel), int32(Sack), int32(Coconut) };

		// trees: a backdrop behind and beside the village, past the camera's reach (Try enforces it); big bushes
		// along the back edge and inside the side walls instead, low enough to see over
		const auto BigBush = { int32(Bush1), int32(Bush2) };
		for (int32 I = 0; I < 46; ++I)
		{
			B.Try(B.Pick(Trees), B.In(-95, 95, 49, 90), B.R.FRandRange(0.8f, 1.3f));
		}
		for (float S : { -1.0f, 1.0f })
		{
			for (int32 I = 0; I < 20; ++I)
			{
				FVector P = B.In(55, 100, 5, 70);
				P.X *= S;
				B.Try(B.Pick(Trees), P, B.R.FRandRange(0.8f, 1.3f));
			}
			for (float Z = 12.0f; Z < 34.0f; Z += 7.0f)
			{
				B.Try(B.Pick(BigBush), FVector(S * B.R.FRandRange(39.5f, 41.5f), 0, Z + B.R.FRandRange(-1.5f, 1.5f)), B.R.FRandRange(1.1f, 1.4f));
			}
		}
		for (float X = -38.0f; X <= 38.0f; X += 9.0f)
		{
			B.Try(B.Pick(BigBush), FVector(X + B.R.FRandRange(-2.0f, 2.0f), 0, B.R.FRandRange(33.5f, 35.5f)), B.R.FRandRange(1.1f, 1.4f));
		}

		// plants and bushes: back strip, side strips, beside and behind every house, the land past the walls
		for (int32 I = 0; I < 45; ++I)
		{
			B.Try(B.Pick(Plants), B.In(-41, 41, 31.5f, 36), B.R.FRandRange(0.8f, 1.3f));
		}
		for (float S : { -1.0f, 1.0f })
		{
			for (int32 I = 0; I < 28; ++I)
			{
				FVector P = B.In(37.5f, 41.8f, 9, 36);
				P.X *= S;
				B.Try(B.Pick(Plants), P, B.R.FRandRange(0.8f, 1.3f));
			}
		}
		for (int32 Hs = 0; Hs < UE_ARRAY_COUNT(Tune::HOUSE_SPOTS); ++Hs)
		{
			const HouseKit::FPlaced H = HouseKit::Place(Hs);   // beside the walls and behind the back wall
			for (int32 I = 0; I < 4; ++I)
			{
				const float Side = B.R.FRandRange(-1.0f, 1.0f) < 0.0f ? -1.0f : 1.0f;
				const FVector P = I < 2 ? H.Centre + FVector(Side * (H.Half.X + B.R.FRandRange(0.7f, 1.4f)), 0, B.R.FRandRange(-0.5f, 1.0f) * H.Half.Y)
					: H.Centre + FVector(B.R.FRandRange(-0.8f, 0.8f) * H.Half.X, 0, H.Half.Y + B.R.FRandRange(0.7f, 1.3f));
				B.Try(B.Pick({ int32(Leafy), int32(Fern), int32(Plant), int32(Bush2) }), P, B.R.FRandRange(0.7f, 1.1f));
			}
		}
		for (int32 I = 0; I < 140; ++I)
		{
			const FVector P = I % 2 ? B.In(-90, 90, 36.5f, 80) : FVector((I % 4 ? -1.0f : 1.0f) * B.R.FRandRange(43, 90), 0, B.R.FRandRange(3, 70));
			B.Try(B.Pick(Plants), P, B.R.FRandRange(0.8f, 1.5f));
		}

		// grass tufts: where the ground is painted grass (back, sides, patches), around houses, past the walls
		for (int32 I = 0; I < 140; ++I)
		{
			B.Try(B.Pick(Grass), B.In(-41.5f, 41.5f, 31, 36), B.R.FRandRange(0.8f, 1.4f));
		}
		for (int32 I = 0; I < 120; ++I)
		{
			FVector P = B.In(38, 41.8f, 8, 36);
			P.X *= I % 2 ? 1.0f : -1.0f;
			B.Try(B.Pick(Grass), P, B.R.FRandRange(0.8f, 1.4f));
		}
		for (int32 I = 0; I < 260; ++I)
		{
			const FVector P = B.In(-40, 40, 8, 31);
			if (GrassPatch(P))
			{
				B.Try(B.Pick(Grass), P, B.R.FRandRange(0.7f, 1.2f));
			}
		}
		for (int32 Hs = 0; Hs < UE_ARRAY_COUNT(Tune::HOUSE_SPOTS); ++Hs)
		{
			const HouseKit::FPlaced H = HouseKit::Place(Hs);
			for (int32 I = 0; I < 8; ++I)
			{
				const float A = B.R.FRandRange(-0.6f, PI + 0.6f);   // sides and back
				const float Out = B.R.FRandRange(0.5f, 1.6f);
				B.Try(B.Pick(Grass), H.Centre + FVector(FMath::Cos(A) * (H.Half.X + Out), 0, FMath::Sin(A) * (H.Half.Y + Out)), B.R.FRandRange(0.7f, 1.2f));
			}
		}
		for (int32 I = 0; I < 220; ++I)
		{
			const FVector P = I % 2 ? B.In(-75, 75, 36.5f, 60) : FVector((I % 4 ? -1.0f : 1.0f) * B.R.FRandRange(42.5f, 75), 0, B.R.FRandRange(8, 50));
			B.Try(B.Pick(Grass), P, B.R.FRandRange(0.8f, 1.5f));
		}

		// the beach: boats pulled up on the sand with their paddles, two moored by the docks, baskets of the catch
		for (float X : { -38.5f, -30.0f, -13.5f, -3.0f, 4.5f, 13.5f, 29.0f, 38.5f })
		{
			const FVector P(X + B.R.FRandRange(-0.8f, 0.8f), 0, B.R.FRandRange(1.2f, 1.6f));
			if (B.Try(Rowboat, P, B.R.FRandRange(0.9f, 1.05f), 90.0f + B.R.FRandRange(-25.0f, 25.0f)))
			{
				B.Try(Paddle, P + FVector(B.R.FRandRange(1.6f, 2.0f), 0, B.R.FRandRange(0.3f, 0.9f)), 1.0f);
			}
		}
		for (float D : { Tune::DOCK_XS[0], Tune::DOCK_XS[2] })
		{
			B.Try(Rowboat, FVector(D + (D < 0.0f ? 4.4f : -4.4f), Tune::SEA_Y - 0.35f, -6.5f), 1.0f, 90.0f + B.R.FRandRange(-8.0f, 8.0f));
		}
		for (float D : Tune::DOCK_XS)
		{
			for (float S : { -1.0f, 1.0f })
			{
				const FVector P(D + S * B.R.FRandRange(3.3f, 4.2f), 0, B.R.FRandRange(0.6f, 2.0f));
				if (B.Try(B.Pick({ int32(Basket1), int32(Basket3) }), P, 1.0f))
				{
					B.Try(Fish, P + FVector(0.1f, 0.34f, 0.05f), 1.0f);
					B.Try(Fish, P + FVector(-0.12f, 0.36f, -0.06f), 0.9f);
				}
			}
		}

		// around the houses: the family's things at the sides and back; three houses cook outside (unlit fire pit)
		for (int32 Hi = 0; Hi < UE_ARRAY_COUNT(Tune::HOUSE_SPOTS); ++Hi)
		{
			const HouseKit::FPlaced H = HouseKit::Place(Hi);   // along the side walls, front half
			const float Front = H.Centre.Z - H.Half.Y;
			const int32 N = B.R.RandRange(2, 4);
			for (int32 I = 0; I < N; ++I)
			{
				const float Side = (I % 2) ? 1.0f : -1.0f;
				B.Try(B.Pick(Clutter), FVector(H.Centre.X + Side * (H.Half.X + B.R.FRandRange(0.6f, 1.1f)), 0, Front + B.R.FRandRange(0.8f, 3.0f)), B.R.FRandRange(0.9f, 1.1f));
			}
			if (Hi % 4 == 1)
			{
				const FVector F(H.Centre.X + (Hi % 8 == 1 ? 1.0f : -1.0f) * (H.Half.X + 1.6f), 0, Front + 1.8f);
				if (B.Try(Firepit, F, 1.0f))
				{
					B.Try(BigPot, F + FVector(0, 0.15f, 0), 0.9f);
					B.Try(Woodpile, F + FVector(0, 0, 1.6f), 1.0f);
					B.Try(Log, F + FVector(0, 0, -1.7f), 0.8f, 0.0f);
				}
			}
		}
		// logs to sit on behind the beach, between the banging rows and the first houses
		for (float X : { -28.0f, -16.0f, 15.0f, 27.0f })
		{
			B.Try(Log, FVector(X + B.R.FRandRange(-1.5f, 1.5f), 0, B.R.FRandRange(8.4f, 9.0f)), B.R.FRandRange(0.8f, 1.0f), B.R.FRandRange(-12.0f, 12.0f));
		}
		return B.Items;
	}
}
