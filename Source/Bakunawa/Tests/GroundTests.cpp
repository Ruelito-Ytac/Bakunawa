// Ground blend pass: the footpaths and the plants along every grass edge.
#include "Misc/AutomationTest.h"
#include "Paths.h"
#include "Ground.h"
#include "Dressing.h"
#include "HouseKit.h"
#include "Tune.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags GroundFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	float SegDist(const Paths::FSeg& S, const FVector2D& P)
	{
		const FVector2D AB = S.B - S.A;
		const float L2 = AB.SizeSquared();
		const float T = L2 > 1e-6f ? FMath::Clamp(FVector2D::DotProduct(P - S.A, AB) / L2, 0.0f, 1.0f) : 0.0f;
		return FVector2D::Distance(P, S.A + AB * T);
	}

	bool Touch(const Paths::FSeg& A, const Paths::FSeg& B)
	{
		// two stretches join when an end (or the plaza's centre) of one lies on the other
		for (const FVector2D& P : { A.A, A.B })
		{
			if (SegDist(B, P) <= B.HalfW + 0.05f) return true;
		}
		for (const FVector2D& P : { B.A, B.B })
		{
			if (SegDist(A, P) <= A.HalfW + 0.05f) return true;
		}
		return false;
	}
}

// One path network: the drum's plaza reaches every house door, no stretch runs through a house, the whole network
// sits inside the mask texture, and the field is 1 on a path and 0 well away from it.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaGroundPaths, "Bakunawa.Ground.Paths", GroundFlags)
bool FBakunawaGroundPaths::RunTest(const FString&)
{
	const TArray<Paths::FSeg>& Segs = Paths::Segments();
	TestTrue(TEXT("there are paths"), Segs.Num() >= 12);
	if (Segs.Num() == 0) return true;

	// connected: flood from the stretch nearest the drum
	int32 Start = 0;
	for (int32 I = 1; I < Segs.Num(); ++I)
	{
		if (SegDist(Segs[I], FVector2D(0, 10.2)) < SegDist(Segs[Start], FVector2D(0, 10.2))) Start = I;
	}
	TestTrue(TEXT("a path at the drum"), SegDist(Segs[Start], FVector2D(0, 10.2)) < 1.5f);
	TArray<bool> Seen;
	Seen.Init(false, Segs.Num());
	TArray<int32> Todo = { Start };
	Seen[Start] = true;
	while (Todo.Num() > 0)
	{
		const int32 C = Todo.Pop();
		for (int32 I = 0; I < Segs.Num(); ++I)
		{
			if (!Seen[I] && Touch(Segs[C], Segs[I]))
			{
				Seen[I] = true;
				Todo.Add(I);
			}
		}
	}
	for (int32 I = 0; I < Segs.Num(); ++I)
	{
		TestTrue(FString::Printf(TEXT("stretch %d joins the network"), I), Seen[I]);
	}
	for (int32 H = 0; H < 12; ++H)
	{
		const FVector Door = HouseKit::Place(H).Door;
		float Best = BIG_NUMBER;
		for (const Paths::FSeg& S : Segs) Best = FMath::Min(Best, SegDist(S, FVector2D(Door.X, Door.Z)));
		TestTrue(FString::Printf(TEXT("house %d's door is on a path"), H), Best < 0.8f);
	}
	for (int32 I = 0; I < Segs.Num(); ++I)
	{
		const Paths::FSeg& S = Segs[I];
		const int32 N = FMath::Max(1, FMath::CeilToInt(FVector2D::Distance(S.A, S.B) / 0.25f));
		for (int32 K = 0; K <= N; ++K)
		{
			const FVector2D P = FMath::Lerp(S.A, S.B, K / float(N));
			TestFalse(FString::Printf(TEXT("stretch %d misses the houses at (%.1f, %.1f)"), I, P.X, P.Y), HouseKit::InFootprint(FVector(P.X, 0, P.Y), 0.0f));
			const float R = S.HalfW + Paths::FADE;
			TestTrue(FString::Printf(TEXT("stretch %d inside the mask"), I), P.X - R > Paths::MASK_X0 && P.X + R < Paths::MASK_X0 + Paths::MASK_W
				&& P.Y - R > Paths::MASK_Z0 && P.Y + R < Paths::MASK_Z0 + Paths::MASK_H);
			TestTrue(TEXT("full on the line"), Paths::Field(P.X, P.Y) > 0.99f);
		}
	}
	TestEqual(TEXT("nothing far from the paths (the bay)"), Paths::Field(0.0f, -20.0f), 0.0f);
	TestEqual(TEXT("nothing far from the paths (the meadow)"), Paths::Field(-70.0f, 60.0f), 0.0f);
	return true;
}

// Flagstones: on the paths, out of the houses, off the drum and the torch poles, never on the beach's sand, never
// two on top of each other, sunk so they stand SHOW out of the ground.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaGroundStones, "Bakunawa.Ground.Stones", GroundFlags)
bool FBakunawaGroundStones::RunTest(const FString&)
{
	const TArray<Paths::FStone> Stones = Paths::Stones();
	TestTrue(TEXT("a few hundred stones"), Stones.Num() >= 200 && Stones.Num() <= 3000);
	int32 Kinds[4] = {};
	for (int32 I = 0; I < Stones.Num(); ++I)
	{
		const Paths::FStone& S = Stones[I];
		const FVector& P = S.PosG;
		const FString Tag = FString::Printf(TEXT("stone %d at (%.1f, %.1f)"), I, P.X, P.Z);
		const float Side = Paths::TILE_M * S.Scale;
		TestTrue(Tag + TEXT(" on a path"), Paths::Field(P.X, P.Z) >= 0.5f);
		TestFalse(Tag + TEXT(" out of the houses"), HouseKit::InFootprint(P, Side * 0.5f));
		TestTrue(Tag + TEXT(" off the drum"), FlatDist(P, FVector(0, 0, 10.2)) > 1.4f);
		TestTrue(Tag + TEXT(" not on the sand"), P.Z >= 8.0f);
		TestTrue(Tag + TEXT(" a known tile"), S.Kind >= 0 && S.Kind <= 3);
		++Kinds[FMath::Clamp(S.Kind, 0, 3)];
		TestTrue(Tag + TEXT(" stone sized"), Side >= 0.5f && Side <= 0.8f);
		TestTrue(Tag + TEXT(" sunk to show a little"), FMath::IsNearlyEqual(P.Y + Paths::TILE_THICK * S.Scale, Paths::SHOW, 0.005));
		for (const FVector& T : Tune::TORCH_SPOTS)
		{
			TestTrue(Tag + TEXT(" clear of a torch pole"), FlatDist(P, T) > 0.55f);
		}
		TestTrue(Tag + TEXT(" clear of the bell's posts"), FlatDist(P, Tune::BELL_POS + FVector(1.6, 0, 0)) > 0.5f && FlatDist(P, Tune::BELL_POS - FVector(1.6, 0, 0)) > 0.5f);
		for (int32 J = I + 1; J < Stones.Num(); ++J)
		{
			if (FlatDist(P, Stones[J].PosG) < 0.45f)
			{
				AddError(Tag + FString::Printf(TEXT(" overlaps stone %d"), J));
			}
		}
	}
	for (int32 K = 0; K < 4; ++K)
	{
		TestTrue(FString::Printf(TEXT("flagstone kind %d is used"), K), Kinds[K] > 0);
	}
	return true;
}

// Plants on every grass edge: no green on a path; along the edges of the green inside the play area (where nothing
// of the game stands) a clump of grass is never more than 0.6 m away; no prop stands on a path.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaGroundEdges, "Bakunawa.Ground.Edges", GroundFlags)
bool FBakunawaGroundEdges::RunTest(const FString&)
{
	for (const Paths::FSeg& S : Paths::Segments())
	{
		const FVector2D M = (S.A + S.B) * 0.5f;
		TestTrue(TEXT("no grass on a path"), Ground::GrassAt(M.X, M.Y) < 0.05f);
	}
	const TArray<Dressing::FDressItem> Items = Dressing::Layout();
	TArray<FVector2D> Clumps;
	for (const Dressing::FDressItem& It : Items)
	{
		if (Dressing::IsCarpet(It.Kind))
		{
			Clumps.Add(FVector2D(It.PosG.X, It.PosG.Z));
		}
		else
		{
			TestTrue(FString::Printf(TEXT("prop %d at (%.1f, %.1f) off the paths"), It.Kind, It.PosG.X, It.PosG.Z), Paths::Field(It.PosG.X, It.PosG.Z) < 0.35f);
		}
	}
	int32 Edge = 0, Covered = 0;
	for (float Z = Ground::SAND_MAX_Z + 0.5f; Z <= 36.0f; Z += 0.5f)
	{
		float Prev = Ground::GrassAt(-42.0f, Z);
		for (float X = -41.9f; X <= 42.0f; X += 0.1f)
		{
			const float G = Ground::GrassAt(X, Z);
			if ((G >= 0.5f) != (Prev >= 0.5f) && Dressing::IsClear(FVector(X, 0, Z), 0.3f))
			{
				++Edge;
				for (const FVector2D& C : Clumps)
				{
					if (FVector2D::DistSquared(C, FVector2D(X, Z)) < 0.36f)
					{
						++Covered;
						break;
					}
				}
			}
			Prev = G;
		}
	}
	AddInfo(FString::Printf(TEXT("grass edge points %d, with a clump within 0.6 m %d"), Edge, Covered));
	TestTrue(TEXT("the play area has grass edges"), Edge >= 50);
	TestTrue(TEXT("nine in ten edge points have a clump"), Covered >= Edge * 9 / 10);
	return true;
}

#endif
