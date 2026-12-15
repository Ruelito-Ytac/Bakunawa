#include "Dressing.h"
#include "Paths.h"
#include "Ground.h"
#include "Shore.h"
#include "HouseKit.h"
#include "Story.h"
#include "Look.h"
#include "Tune.h"
#include "Math/RandomStream.h"

namespace Dressing
{
	const FKindInfo& Info(int32 Kind)
	{
		//                        path              size   byH    radius shadow
		static const FKindInfo Infos[Count] = {
			/* SGrass1    */ { Look::SGrass1,    0.55f, true,  0.2f,  false, true },
			/* SGrass2    */ { Look::SGrass2,    0.5f,  true,  0.2f,  false, true },
			/* SGrass3    */ { Look::SGrass3,    0.3f,  true,  0.2f,  false, true },
			/* SGrass4    */ { Look::SGrass4,    0.7f,  true,  0.2f,  false, true },
			/* SGrass5    */ { Look::SGrass5,    0.55f, true,  0.15f, false, true },
			/* SFlower1   */ { Look::SFlower1,   0.56f, false, 0.2f,  false, true },   // heads 18-32 cm up: on the grass
			/* SFlower2   */ { Look::SFlower2,   0.6f,  false, 0.2f,  false, true },
			/* SFlower3   */ { Look::SFlower3,   0.57f, false, 0.2f,  false, true },
			/* Bush1      */ { Look::Bush1,      1.3f,  true,  0.8f,  true },
			/* Bush2      */ { Look::Bush2,      1.8f,  true,  1.1f,  true },
			/* Broadleaf1 */ { Look::Broadleaf1, 10.0f, true,  1.5f,  true },
			/* Broadleaf2 */ { Look::Broadleaf2, 8.5f,  true,  1.5f,  true },
			/* Birch1     */ { Look::Birch1,     9.5f,  true,  1.2f,  true },
			/* Birch2     */ { Look::Birch2,     10.0f, true,  1.2f,  true },
			/* PalmA      */ { Look::PalmA,      9.0f,  true,  1.0f,  true },    // the user's Tripo palms and banana
			/* PalmB      */ { Look::PalmB,      8.5f,  true,  1.0f,  true },
			/* Banana     */ { Look::Banana,     2.6f,  true,  0.9f,  true,  false, true },
			/* Bangka     */ { Look::Bangka,     3.06f, false, 1.7f,  true },    // the outrigger span; the hull is 3 m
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
			/* Pebble1    */ { Look::Stone1,     0.3f,  false, 0.15f, true },
			/* Pebble2    */ { Look::Stone2,     0.3f,  false, 0.15f, true },
			/* Rock1      */ { Look::Rock1,      0.7f,  false, 0.35f, true },
			/* Rock3      */ { Look::Rock3,      0.7f,  false, 0.35f, true },
			/* Fence      */ { Look::Fence,      1.85f, false, 0.3f,  true },    // 2.3 m in the pack, x0.8 like the houses
		};
		return Infos[Kind];
	}

	bool IsPlant(int32 Kind)
	{
		return Kind >= SGrass1 && Kind <= Banana;
	}

	bool IsTree(int32 Kind)
	{
		return Kind >= Broadleaf1 && Kind <= Birch2;
	}

	bool IsPalm(int32 Kind)
	{
		return Kind == PalmA || Kind == PalmB;
	}

	bool IsCarpet(int32 Kind)
	{
		return Kind >= SGrass1 && Kind <= SFlower3;
	}

	bool IsClear(const FVector& P, float R)
	{
		if (HouseKit::InFootprint(P, R))   // the bahay kubo (HouseKit.h)
		{
			return false;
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
		// Chapter 0: the bangka's lane and where Lola, Ana and Ben stand
		const float LaneLo = FMath::Min(Story::BANGKA_FROM.X, Story::BANGKA_TO.X) - Story::BANGKA_HALF_LEN;
		const float LaneHi = FMath::Max(Story::BANGKA_FROM.X, Story::BANGKA_TO.X) + Story::BANGKA_HALF_LEN;
		if (P.X > LaneLo - R - 0.3f && P.X < LaneHi + R + 0.3f && FMath::Abs(P.Z - Story::BANGKA_FROM.Z) < Story::BANGKA_HALF_W + 0.9f + R)
		{
			return false;
		}
		for (const FVector& S : { Story::LOLA_SHORE, Story::LOLA_DRUM, Story::ANA_DRUM, Story::BEN_DRUM })
		{
			if (FlatDist(P, S) < 1.3f + R)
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
		/** Flowers grow in patches (a few metres across), not dotted evenly or in a row along an edge. */
		bool FlowerPatch(float X, float Z)
		{
			return FMath::Sin(X * 0.9f + Z * 0.4f) + FMath::Sin(X * 0.37f - Z * 0.8f + 1.3f) > 1.2f;
		}

		struct FBuilder
		{
			FRandomStream R{ 20261213 };
			TArray<FDressItem> Items;

			/** MaxField: how far onto a path's edge it may stand (Paths::Field); low grass may lean over the edge. */
			bool Try(int32 Kind, const FVector& P, float Scale, float Yaw = -1.0f, float MaxField = 0.35f)
			{
				if (!IsClear(P, FMath::Max(0.3f, Info(Kind).Radius * Scale)) || Paths::Field(P.X, P.Z) >= MaxField)
				{
					return false;   // nothing stands on a footpath (Paths.h)
				}
				// trees (no collision) stay where the follow camera can never be, or leaves fill the screen; a plant
				// whose leaves fade near the camera may stand anywhere
				const float Tall = Info(Kind).SizeM * Scale;
				if (Info(Kind).bByHeight && Tall >= 3.0f && !Info(Kind).bCameraFade)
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
	}

	TArray<FDressItem> Layout()
	{
		FBuilder B;
		const auto Clutter = { int32(Basket1), int32(Basket2), int32(Basket3), int32(Bucket), int32(Crate), int32(Barrel), int32(Sack), int32(Coconut) };
		// the user's Tripo coconut palms, all just past the camera's reach (Try enforces it): on the sand at both ends of
		// the beach, down the village's sides and in a grove behind the back row of houses, with bananas among them
		const auto Palms = { int32(PalmA), int32(PalmB) };
		for (float S : { -1.0f, 1.0f })
		{
			for (int32 I = 0; I < 14; ++I)
			{
				const float X = S * B.R.FRandRange(54.0f, 84.0f);
				const float Z0 = Shore::LipEdge(X) + 1.5f;
				B.Try(B.Pick(Palms), FVector(X, 0, B.R.FRandRange(Z0, Z0 + 6.5f)), B.R.FRandRange(0.85f, 1.15f));
			}
			for (int32 I = 0; I < 10; ++I)
			{
				B.Try(B.Pick(Palms), FVector(S * B.R.FRandRange(55.0f, 64.0f), 0, B.R.FRandRange(12.0f, 52.0f)), B.R.FRandRange(0.85f, 1.15f));
			}
		}
		for (int32 I = 0; I < 26; ++I)
		{
			B.Try(B.Pick(Palms), B.In(-62, 62, 49, 58), B.R.FRandRange(0.85f, 1.15f));
		}
		for (int32 I = 0; I < 16; ++I)
		{
			const FVector P = I % 2 ? B.In(-62, 62, 47, 58) : FVector((I % 4 ? -1.0f : 1.0f) * B.R.FRandRange(52.0f, 64.0f), 0, B.R.FRandRange(10.0f, 50.0f));
			B.Try(Banana, P, B.R.FRandRange(1.5f, 1.9f));   // 3.9-4.9 m
		}
		// bananas at the houses' back corners, 3.5-4.2 m (the user found 2-2.5 m too small, 2026-12-15): taller than the
		// follow camera (~2.9 m up), so their leaves fade near it (bCameraFade); 1.4-1.8 m off the side wall, clear of the
		// footprint with their bigger keep-out; placed before the family's things
		for (int32 Hi = 0; Hi < UE_ARRAY_COUNT(Tune::HOUSE_SPOTS); ++Hi)
		{
			const HouseKit::FPlaced H = HouseKit::Place(Hi);
			for (float Side : { -1.0f, 1.0f })
			{
				const FVector P(H.Centre.X + Side * (H.Half.X + B.R.FRandRange(1.4f, 1.8f)), 0, H.Centre.Z + H.Half.Y - B.R.FRandRange(0.6f, 2.4f));
				if (B.R.FRand() < 0.75f)
				{
					B.Try(Banana, P, B.R.FRandRange(1.35f, 1.6f));
				}
			}
		}
		// trees: the StyleHex broadleaf forest further back and out to the sides, birches at the back only
		const auto Broad = { int32(Broadleaf1), int32(Broadleaf2) };
		const auto Back = { int32(Broadleaf1), int32(Broadleaf2), int32(Birch1), int32(Birch2) };
		const auto Bush = { int32(Bush1), int32(Bush2) };
		for (int32 I = 0; I < 46; ++I)
		{
			B.Try(B.Pick(Back), B.In(-95, 95, 60, 92), B.R.FRandRange(0.8f, 1.3f));
		}
		for (float S : { -1.0f, 1.0f })
		{
			for (int32 I = 0; I < 20; ++I)
			{
				FVector P = B.In(67, 100, 5, 72);
				P.X *= S;
				B.Try(B.Pick(Broad), P, B.R.FRandRange(0.8f, 1.3f));
			}
		}

		// bushes: a broken hedge along the carpet's edge just outside the play area, and some out in the meadows
		for (float X = -41.0f; X <= 41.0f; X += 4.5f)
		{
			B.Try(B.Pick(Bush), FVector(X + B.R.FRandRange(-1.2f, 1.2f), 0, B.R.FRandRange(37.6f, 39.0f)), B.R.FRandRange(0.8f, 1.2f));
		}
		for (float S : { -1.0f, 1.0f })
		{
			for (float Z = 12.0f; Z <= 36.0f; Z += 4.5f)
			{
				B.Try(B.Pick(Bush), FVector(S * B.R.FRandRange(43.6f, 45.0f), 0, Z + B.R.FRandRange(-1.2f, 1.2f)), B.R.FRandRange(0.8f, 1.2f));
			}
		}
		for (int32 I = 0; I < 70; ++I)
		{
			const FVector P = I % 2 ? B.In(-80, 80, 40, 90) : FVector((I % 4 ? -1.0f : 1.0f) * B.R.FRandRange(47, 85), 0, B.R.FRandRange(12, 70));
			B.Try(B.Pick(Bush), P, B.R.FRandRange(0.7f, 1.3f));
		}

		// the carpet: grass clumps on a jittered 0.8 m grid wherever the ground is green outside the play area (1 in 6 a
		// flower clump), stopping at the beach's sand
		const auto Carpet = { int32(SGrass1), int32(SGrass2), int32(SGrass3), int32(SGrass4), int32(SGrass5) };
		const auto Flowers = { int32(SFlower1), int32(SFlower2), int32(SFlower3) };
		for (float Z = Ground::SAND_MIN_Z; Z <= 95.0f; Z += 0.8f)
		{
			for (float X = -85.0f; X <= 85.0f; X += 0.8f)
			{
				const FVector P(X + B.R.FRandRange(-0.3f, 0.3f), 0, Z + B.R.FRandRange(-0.3f, 0.3f));
				const bool bFlower = B.R.RandRange(0, 5) == 0;
				const int32 Kind = bFlower ? B.Pick(Flowers) : B.Pick(Carpet);
				const float Scale = B.R.FRandRange(0.8f, 1.3f);
				if ((FMath::Abs(P.X) > 42.5f || P.Z > 36.5f) && Ground::GrassAt(P.X, P.Z) >= 0.5f)
				{
					B.Try(Kind, P, Scale);
				}
			}
		}

		// inside the play area: only low tufts on the grass, 1.2 m apart, off every gameplay spot (look pass 5: the whole
		// village is grass now; ground grill: denser, so the lawn reads as grass further off), flowers in patches
		for (float Z = Ground::SAND_MIN_Z; Z <= 36.5f; Z += 1.2f)
		{
			for (float X = -42.5f; X <= 42.5f; X += 1.2f)
			{
				const FVector P(X + B.R.FRandRange(-0.35f, 0.35f), 0, Z + B.R.FRandRange(-0.35f, 0.35f));
				const int32 Kind = FlowerPatch(P.X, P.Z) && B.R.FRand() < 0.6f ? B.Pick(Flowers) : B.Pick({ int32(SGrass3), int32(SGrass5) });
				const float Scale = B.R.FRandRange(0.8f, 1.0f);
				if (FMath::Abs(P.X) <= 42.5f && P.Z <= 36.5f && Ground::GrassAt(P.X, P.Z) >= 0.6f)
				{
					B.Try(Kind, P, Scale);
				}
			}
		}

		// ground blend pass: every edge of the green in the play area (look pass 5: the paths' sides and the beach's)
		// gets a fringe of clumps, so grass meets path or sand in tufts instead of a painted line; the odd rock sits just
		// inside the grass. Cells of EDGE_CELL m: one whose corners straddle 0.5 holds the edge, a clump at its middle.
		constexpr float EDGE_CELL = 0.4f;
		constexpr float EDGE_FIELD = 0.75f;   // edge clumps may stand this far onto the soil margin (Field ~0.13 m out)
		auto Low = [](int32 Kind, float Scale) { return FMath::Min(Scale, 0.6f / Info(Kind).SizeM); };   // knee-high at most
		for (float Z = Ground::SAND_MIN_Z; Z <= 36.6f; Z += EDGE_CELL)
		{
			for (float X = -42.6f; X <= 42.6f; X += EDGE_CELL)
			{
				const float G00 = Ground::GrassAt(X, Z), G10 = Ground::GrassAt(X + EDGE_CELL, Z);
				const float G01 = Ground::GrassAt(X, Z + EDGE_CELL), G11 = Ground::GrassAt(X + EDGE_CELL, Z + EDGE_CELL);
				const float Lo = FMath::Min(FMath::Min(G00, G10), FMath::Min(G01, G11));
				const float Hi = FMath::Max(FMath::Max(G00, G10), FMath::Max(G01, G11));
				if (Lo >= 0.5f || Hi < 0.5f)
				{
					continue;
				}
				const FVector P(X + 0.5f * EDGE_CELL + B.R.FRandRange(-0.05f, 0.05f), 0, Z + 0.5f * EDGE_CELL + B.R.FRandRange(-0.05f, 0.05f));
				const int32 Kind = FlowerPatch(P.X, P.Z) && B.R.FRand() < 0.5f ? B.Pick(Flowers) : B.Pick({ int32(SGrass1), int32(SGrass2), int32(SGrass4), int32(SGrass5) });
				if (Ground::GrassAt(P.X, P.Z) >= 0.15f)   // a sharp corner can leave the cell's middle off the green
				{
					// on the grass's line itself (Paths::GRASS_EDGE), leaning over the soil margin
					B.Try(Kind, P, Low(Kind, B.R.FRandRange(0.6f, 0.95f)), -1.0f, EDGE_FIELD);
				}
				// a second, fuller clump a step into the green
				const FVector2D Up = FVector2D(G10 + G11 - G00 - G01, G01 + G11 - G00 - G10).GetSafeNormal();
				if (B.R.FRand() < 0.6f && !Up.IsZero())
				{
					const int32 Full = B.Pick(Carpet);
					B.Try(Full, P + FVector(Up.X, 0, Up.Y) * B.R.FRandRange(0.3f, 0.5f), Low(Full, B.R.FRandRange(0.8f, 1.1f)));
				}
				if (B.R.RandRange(0, 45) == 0)
				{
					B.Try(B.Pick({ int32(Rock1), int32(Rock3) }), P + FVector(Up.X, 0, Up.Y) * 0.5f, B.R.FRandRange(0.5f, 1.0f));
				}
			}
		}
		// stray tufts on the dirt just outside the green: the grass thins out instead of stopping
		for (float Z = Ground::SAND_MIN_Z; Z <= 36.5f; Z += 1.0f)
		{
			for (float X = -42.5f; X <= 42.5f; X += 1.0f)
			{
				const FVector P(X + B.R.FRandRange(-0.4f, 0.4f), 0, Z + B.R.FRandRange(-0.4f, 0.4f));
				const float G = Ground::GrassAt(P.X, P.Z);
				if (G >= 0.12f && G < 0.45f && B.R.FRand() < 0.5f)
				{
					B.Try(B.Pick({ int32(SGrass3), int32(SGrass5) }), P, B.R.FRandRange(0.5f, 0.75f), -1.0f, EDGE_FIELD);
				}
			}
		}
		// a few small stones along the dirt lanes' sides (look pass 5: none by the paved paths, whose fitted stones end
		// in the grass)
		for (const Paths::FSeg& S : Paths::Segments())
		{
			const FVector2D AB = S.B - S.A;
			const float Len = AB.Size();
			if (S.bPaved || Len < 1e-3f)
			{
				continue;
			}
			const FVector2D Dir = AB / Len;
			for (float T = 0.0f; T < Len; T += B.R.FRandRange(1.5f, 3.0f))
			{
				const FVector2D Out = FVector2D(-Dir.Y, Dir.X) * (B.R.FRand() < 0.5f ? -1.0f : 1.0f);
				if (B.R.FRand() < 0.4f)
				{
					const FVector2D P = S.A + Dir * T + Out * (S.HalfW + B.R.FRandRange(0.5f, 0.8f));
					B.Try(B.Pick({ int32(Pebble1), int32(Pebble2) }), FVector(P.X, 0, P.Y), B.R.FRandRange(0.6f, 1.2f));
				}
			}
		}
		// wooden fences along the village's sides, outside the play area, open where the street and the walk leave
		for (float S : { -1.0f, 1.0f })
		{
			for (float Z = 10.6f; Z + 1.85f <= 36.4f; Z += 1.85f)
			{
				const float Mid = Z + 0.925f;
				if (FMath::Abs(Mid - 19.6f) < 2.2f)
				{
					continue;
				}
				B.Try(Fence, FVector(S * 43.3f, 0, Mid), 1.0f, B.R.FRandRange(-2.0f, 2.0f) + (S < 0.0f ? 180.0f : 0.0f));
			}
		}

		// the beach: boats pulled up on the sand with their paddles, two moored by the docks, baskets of the catch
		// (the boat at x -13.6 is Chapter 0's bangka: ABakunawaGame places it, see Story.h)
		for (float X : { -38.5f, -30.0f, -3.0f, 4.5f, 13.5f, 29.0f, 38.5f })
		{
			const FVector P(X + B.R.FRandRange(-0.8f, 0.8f), 0, B.R.FRandRange(1.2f, 1.6f));
			if (B.Try(Bangka, P, B.R.FRandRange(0.9f, 1.05f), B.R.FRandRange(-25.0f, 25.0f)))   // hull (mesh Y) along the beach
			{
				B.Try(Paddle, P + FVector(B.R.FRandRange(1.6f, 2.0f), 0, B.R.FRandRange(0.3f, 0.9f)), 1.0f);
			}
		}
		for (float D : { Tune::DOCK_XS[0], Tune::DOCK_XS[2] })
		{
			B.Try(Bangka, FVector(D + (D < 0.0f ? 4.4f : -4.4f), Tune::SEA_Y - 0.35f, -6.5f), 1.0f, B.R.FRandRange(-8.0f, 8.0f));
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

		// around the houses: the family's things at the sides and back; three houses cook outside (unlit fire pit). The
		// things go round in turn (a placed one moves on), so every kind turns up however the paths fall
		const TArray<int32> ClutterTurn(Clutter);
		int32 NextClutter = 0;
		for (int32 Hi = 0; Hi < UE_ARRAY_COUNT(Tune::HOUSE_SPOTS); ++Hi)
		{
			const HouseKit::FPlaced H = HouseKit::Place(Hi);   // along the side walls, front half
			const float Front = H.Centre.Z - H.Half.Y;
			const int32 N = B.R.RandRange(2, 4);
			for (int32 I = 0; I < N; ++I)
			{
				const float Side = (I % 2) ? 1.0f : -1.0f;
				if (B.Try(ClutterTurn[NextClutter % ClutterTurn.Num()], FVector(H.Centre.X + Side * (H.Half.X + B.R.FRandRange(0.6f, 1.1f)), 0, Front + B.R.FRandRange(0.8f, 3.0f)), B.R.FRandRange(0.9f, 1.1f)))
				{
					++NextClutter;
				}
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
		for (float X : { -36.5f, 37.0f })   // benches by the street (they sat on the walk before it was a path)
		{
			B.Try(Log, FVector(X + B.R.FRandRange(-0.3f, 0.3f), 0, B.R.FRandRange(21.8f, 22.0f)), B.R.FRandRange(0.8f, 0.9f), 90.0f + B.R.FRandRange(-8.0f, 8.0f));
		}
		// colourful trees (the reference picture): the land is cut into 16 m cells; about one cell in three is a
		// coloured grove, where most trees take its colour; the groves take red, pink and gold in turn as they turn up
		// (2026-12-15: a hash of the cell picked the colour, and with the forest moved back for the palms one colour
		// never came up)
		TMap<int32, int32> GroveTint;
		for (FDressItem& It : B.Items)
		{
			if (!IsTree(It.Kind))
			{
				continue;
			}
			const int32 Cx = FMath::FloorToInt(It.PosG.X / 16.0f), Cz = FMath::FloorToInt(It.PosG.Z / 16.0f);
			const uint32 H = HashCombine(GetTypeHash(Cx * 7919 + 13), GetTypeHash(Cz * 104729 + 7));
			const uint32 Pick = (H ^ (H >> 13)) * 2654435761u;
			if ((Pick >> 8) % 100 < 30 && B.R.FRand() < 0.75f)
			{
				const int32 Cell = Cx * 7919 + Cz;
				if (!GroveTint.Contains(Cell))
				{
					GroveTint.Add(Cell, 1 + GroveTint.Num() % 3);   // TINT_RED .. TINT_GOLD
				}
				It.Tint = GroveTint[Cell];
			}
		}
		return B.Items;
	}
}
