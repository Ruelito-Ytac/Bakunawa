// Automation tests for the look: pack assets, dressing layout, animation timing.
// Run: Tools/run.ps1 -Tests -Filter Bakunawa.Look (or Bakunawa.Anim)
#include "Misc/AutomationTest.h"
#include "KidAnim.h"
#include "Look.h"
#include "Dressing.h"
#include "Tune.h"
#include "VillageGeo.h"
#include "Shore.h"
#include "DockLayout.h"
#include "HouseKit.h"
#include "Ground.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"

#if WITH_AUTOMATION_TESTS

static constexpr EAutomationTestFlags LookTestFlags =
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter;

// Every pack asset the game loads by path must exist (a typo or a moved asset shows up here, not as a grey hole).
// The user's Tripo models are hollow shells whose faces point outward only: their material draws both sides, or a
// roof slope seen from below and the far wall seen through a window vanish (user report, 2026-12-15). A plant that
// may stand tall where the follow camera goes (bCameraFade: the bananas) wears the masked material whose leaves
// dither out near the camera.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaLookTripoMaterials, "Bakunawa.Look.TripoMaterials", LookTestFlags)
bool FBakunawaLookTripoMaterials::RunTest(const FString&)
{
	const TCHAR* Tripo[] = { Look::KuboA, Look::KuboB, Look::KuboC, Look::KuboD, Look::Drum, Look::Bell, Look::BellFrame,
		Look::Bangka, Look::PalmA, Look::PalmB, Look::Banana };
	for (const TCHAR* Path : Tripo)
	{
		const UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, Path);
		const UMaterialInterface* Mat = Mesh ? Mesh->GetMaterial(0) : nullptr;
		if (TestNotNull(FString::Printf(TEXT("%s has a material"), Path), Mat))
		{
			TestTrue(FString::Printf(TEXT("%s draws both sides"), Path), Mat->IsTwoSided());
		}
	}
	TestTrue(TEXT("bananas fade near the camera"), Dressing::Info(Dressing::Banana).bCameraFade);
	for (int32 Kind = 0; Kind < Dressing::Count; ++Kind)
	{
		const Dressing::FKindInfo& K = Dressing::Info(Kind);
		if (!K.bCameraFade)
		{
			continue;
		}
		const UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, K.Path);
		const UMaterialInterface* Mat = Mesh ? Mesh->GetMaterial(0) : nullptr;
		TestTrue(FString::Printf(TEXT("%s: a masked material (the camera fade)"), K.Path), Mat && Mat->GetBlendMode() == BLEND_Masked);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaLookAssetsLoad, "Bakunawa.Look.AssetsLoad", LookTestFlags)
bool FBakunawaLookAssetsLoad::RunTest(const FString&)
{
	TestTrue(TEXT("the list is not empty"), UE_ARRAY_COUNT(Look::All) > 0);
	for (const TCHAR* Path : Look::All)
	{
		TestNotNull(FString::Printf(TEXT("loads %s"), Path), LoadObject<UObject>(nullptr, Path));
	}
	return true;
}

// Set dressing must never sit on a gameplay read: house door discs, torches, the bell, the drum, the docks' walkways,
// the villagers' banging rows on the beach.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaLookDressingClear, "Bakunawa.Look.DressingClear", LookTestFlags)
bool FBakunawaLookDressingClear::RunTest(const FString&)
{
	// the keep-out rule itself
	for (const FVector2D& H : Tune::HOUSE_SPOTS)
	{
		TestFalse(TEXT("a house door disc is not clear"), Dressing::IsClear(FVector(H.X, 0, H.Y - 3.0), 0.5f));
		TestFalse(TEXT("inside a house is not clear"), Dressing::IsClear(FVector(H.X + 1.5, 0, H.Y + 1.0), 0.5f));
	}
	for (const FVector& T : Tune::TORCH_SPOTS)
	{
		TestFalse(TEXT("a torch is not clear"), Dressing::IsClear(T + FVector(1.5, 0, 0), 0.5f));
	}
	TestFalse(TEXT("the bell is not clear"), Dressing::IsClear(Tune::BELL_POS + FVector(1.0, 0, 1.0), 0.5f));
	TestFalse(TEXT("the drum is not clear"), Dressing::IsClear(FVector(0, 0, 10.0), 0.5f));
	TestFalse(TEXT("a banging row is not clear"), Dressing::IsClear(FVector(12.0, 0, 5.5), 0.5f));
	for (float D : Tune::DOCK_XS)
	{
		TestFalse(TEXT("a dock walkway is not clear"), Dressing::IsClear(FVector(D + 1.0, 0, -4.0), 0.5f));
		TestFalse(TEXT("a dock head is not clear"), Dressing::IsClear(FVector(D, 0, 1.5), 0.5f));
	}
	TestTrue(TEXT("behind the village is clear"), Dressing::IsClear(FVector(0, 0, 34.0), 0.5f));
	TestTrue(TEXT("past the side wall is clear"), Dressing::IsClear(FVector(50.0, 0, 20.0), 2.0f));

	// the layout keeps to it
	const TArray<Dressing::FDressItem> Items = Dressing::Layout();
	TestTrue(TEXT("the village is dressed (> 300 items)"), Items.Num() > 300);
	int32 Kinds[Dressing::Count] = {};
	for (const Dressing::FDressItem& It : Items)
	{
		++Kinds[It.Kind];
		const float R = FMath::Max(0.3f, Dressing::Info(It.Kind).Radius * It.Scale);
		if (!Dressing::IsClear(It.PosG, R))
		{
			AddError(FString::Printf(TEXT("kind %d at (%.1f, %.1f) r %.2f sits on a gameplay spot"), It.Kind, It.PosG.X, It.PosG.Z, R));
		}
	}
	for (int32 K = 0; K < Dressing::Count; ++K)
	{
		TestTrue(FString::Printf(TEXT("kind %d is used"), K), Kinds[K] > 0);
	}
	TestEqual(TEXT("same layout every run"), Dressing::Layout().Num(), Items.Num());
	return true;
}

// The spoon must hit the pot right when the sound plays (a late bang reads as lag): contact within 0.06 s of the
// strike, back up and ready well before the next beat (0.4 s; beats are >= 0.55 s apart at 108 BPM).
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaAnimBangContact, "Bakunawa.Anim.BangContact", LookTestFlags)
bool FBakunawaAnimBangContact::RunTest(const FString&)
{
	TestTrue(TEXT("ready (up) at the strike"), KidPose::StrikeOffset(0.0f) < 0.2f);
	TestTrue(TEXT("contact by 0.06 s"), KidPose::StrikeOffset(0.06f) > 0.95f);
	TestTrue(TEXT("back up by 0.4 s"), KidPose::StrikeOffset(0.4f) < 0.1f);
	TestTrue(TEXT("no stroke long after"), KidPose::StrikeOffset(5.0f) < 0.01f);
	return true;
}

// The first hit after a pause (running up to a sleeping house) must land on the pot too, not stop short while the
// arm is still easing out of its relaxed carry.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaAnimFirstBang, "Bakunawa.Anim.FirstBangReaches", LookTestFlags)
bool FBakunawaAnimFirstBang::RunTest(const FString&)
{
	TestTrue(TEXT("relaxed arm still reaches the pot at contact"), KidPose::SpoonWeight(0.0f, 0.06f) > 0.95f);
	TestTrue(TEXT("relaxed long after a strike"), KidPose::SpoonWeight(0.0f, 5.0f) < 0.01f);
	TestTrue(TEXT("engaged stays on the IK"), KidPose::SpoonWeight(1.0f, 5.0f) > 0.99f);
	return true;
}

// Trees have no collision, so the follow camera (7.5 m behind you, anywhere in the play area) must never end up in a
// canopy: leaves filling the screen hide the hazard circles.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaLookTreesOutOfCamera, "Bakunawa.Look.TreesOutOfCamera", LookTestFlags)
bool FBakunawaLookTreesOutOfCamera::RunTest(const FString&)
{
	int32 Trees = 0;
	for (const Dressing::FDressItem& It : Dressing::Layout())
	{
		const Dressing::FKindInfo& K = Dressing::Info(It.Kind);
		const float Tall = K.SizeM * It.Scale;
		if (!K.bByHeight || Tall < 3.0f || K.bCameraFade)   // leaves that fade near the camera may stand anywhere (TripoMaterials)
		{
			continue;
		}
		++Trees;
		const float Canopy = 0.45f * Tall;
		const bool bOut = FMath::Abs(It.PosG.X) >= Dressing::CAMERA_SIDE_X + Canopy || It.PosG.Z >= Dressing::CAMERA_BACK_Z + Canopy;
		TestTrue(FString::Printf(TEXT("tree at (%.1f, %.1f) out of the camera's reach"), It.PosG.X, It.PosG.Z), bOut);
	}
	TestTrue(TEXT("there is still a forest"), Trees >= 60);
	return true;
}

// A dock's planks must end at the shore: on the land their top would share the ground's plane and flicker.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaLookDockMeetsShore, "Bakunawa.Look.DockMeetsShore", LookTestFlags)
bool FBakunawaLookDockMeetsShore::RunTest(const FString&)
{
	for (float X : Tune::DOCK_XS)
	{
		FVector C, S;
		VillageGeo::DockWalkway(X, C, S);
		TestTrue(TEXT("walkway ends at the shore (z <= 0)"), C.Z + S.Z * 0.5 <= 0.001);
		TestTrue(TEXT("walkway still reaches the platform (z -11.5)"), C.Z - S.Z * 0.5 <= -11.499);
	}
	return true;
}

// The land must never show its vertical face: a bank from the land's top edge to under the water. Look pass 5: above
// the water it is an arc (the user's sketch): flat at the lip, steeper at every point, no sharp break between two
// pieces, and too steep to stand on below SLIDE_BELOW (kids slide in there, as they fell in before).
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaLookBankProfile, "Bakunawa.Look.BankProfile", LookTestFlags)
bool FBakunawaLookBankProfile::RunTest(const FString&)
{
	for (float X = -200.0f; X <= 200.0f; X += 0.7f)
	{
		TArray<FVector2D> P;
		Shore::BankProfile(X, P);
		if (!TestTrue(TEXT("has points past the dry ones"), P.Num() > Shore::DryPoints))
		{
			return false;
		}
		TestTrue(TEXT("starts at the land's top edge"), P[0].Equals(FVector2D(0, 0), 1e-4));
		TestTrue(TEXT("ends well under the water"), P.Last().Y < Tune::SEA_Y - 1.2);
		TestTrue(TEXT("the dry points reach the water"), P[Shore::DryPoints - 1].Y <= Tune::SEA_Y);
		double PrevDeg = -1.0;
		for (int32 I = 1; I < P.Num(); ++I)
		{
			TestTrue(TEXT("goes out and down"), P[I].X < P[I - 1].X && P[I].Y < P[I - 1].Y);
			const bool bDry = I >= 2 && P[I - 1].Y > Tune::SEA_Y;
			if (bDry)
			{
				const double Deg = FMath::RadiansToDegrees(FMath::Atan2(P[I - 1].Y - P[I].Y, P[I - 1].X - P[I].X));
				TestTrue(FString::Printf(TEXT("an arc: steeper at every point at x %.1f (%.0f after %.0f deg)"), X, Deg, PrevDeg), Deg > PrevDeg);
				TestTrue(FString::Printf(TEXT("no sharp break at x %.1f (%.0f after %.0f deg)"), X, Deg, PrevDeg), Deg - FMath::Max(PrevDeg, 0.0) <= 15.0);
				if (P[I - 1].Y < -Shore::SLIDE_BELOW)
				{
					TestTrue(FString::Printf(TEXT("too steep to stand on near the water at x %.1f (%.0f deg)"), X, Deg), Deg > 34.0);
				}
				PrevDeg = Deg;
			}
		}
		TestTrue(FString::Printf(TEXT("steep where it meets the water at x %.1f (%.0f deg)"), X, PrevDeg), PrevDeg > 40.0);
		// the walkable sand lip past the old straight edge: nearly flat, out 0.1 .. 0.7 m, none in front of a dock
		const double LipDeg = FMath::RadiansToDegrees(FMath::Atan2(-P[1].Y, -P[1].X));
		TestTrue(TEXT("lip is walkable"), LipDeg < 10.0);
		float DockDist = 1e9f;
		for (float D : Tune::DOCK_XS)
		{
			DockDist = FMath::Min(DockDist, FMath::Abs(X - D));
		}
		const bool bReach = DockDist < 2.6f ? P[1].X > -0.02 : DockDist < 4.1f ? P[1].X >= -0.7 : P[1].X <= -0.1 && P[1].X >= -0.7;
		TestTrue(TEXT("lip reach"), bReach);
		const float W = Shore::Waterline(X);
		TestTrue(TEXT("waterline on the bank"), W < P[1].X && W > P.Last().X);
	}
	return true;
}

// Swimmers are held off the bank by its collision; they must still count as at the edge (and climb out after
// SELF_CLIMB, as at the old wall), while a kid flung 4.5 m out has to swim in first.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaLogicSwimEdge, "Bakunawa.Logic.SwimEdge", LookTestFlags)
bool FBakunawaLogicSwimEdge::RunTest(const FString&)
{
	for (float X = -40.0f; X <= 40.0f; X += 0.9f)
	{
		const float Held = Shore::Waterline(X) - Tune::KID_RADIUS - 0.25f;
		TestTrue(FString::Printf(TEXT("held at the bank at x %.1f is at the edge"), X), VillageGeo::AtEdge(FVector(X, Tune::SEA_Y - 1.0f, Held)));
		bool bByDock = false;
		for (float D : Tune::DOCK_XS)
		{
			bByDock |= FMath::Abs(X - D) < 3.6f;   // beside a walkway, 4.5 m out is next to the planks
		}
		if (!bByDock)
		{
			TestFalse(TEXT("4.5 m out is not"), VillageGeo::AtEdge(FVector(X, Tune::SEA_Y - 1.0f, -4.5f)));
		}
	}
	for (float D : Tune::DOCK_XS)
	{
		TestTrue(TEXT("beside a walkway is at the edge"), VillageGeo::AtEdge(FVector(D + 2.6f, Tune::SEA_Y - 1.0f, -6.0f)));
	}
	return true;
}

// The docks are dressed with the pack's bridge pieces, plank deck and posts: the planks must cover exactly where kids
// walk (no gaps, no floating or sunken feet), the posts stay under/at the docks and stand in the water.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaLookDockPieces, "Bakunawa.Look.DockPieces", LookTestFlags)
bool FBakunawaLookDockPieces::RunTest(const FString&)
{
	using namespace DockLayout;
	for (float D : Tune::DOCK_XS)
	{
		const TArray<FPiece> Ps = Pieces(D);
		auto Covered = [&](int32 Kind, double X, double Z)
		{
			for (const FPiece& P : Ps)
			{
				FVector Mn, Mx;
				Bounds(P, Mn, Mx);
				if (P.Kind == Kind && X >= Mn.X && X <= Mx.X && Z >= Mn.Z && Z <= Mx.Z)
				{
					return true;
				}
			}
			return false;
		};
		for (double Z = -0.05; Z >= -11.45; Z -= 0.1)
		{
			for (double X = D - 2.15; X <= D + 2.15; X += 0.43)
			{
				TestTrue(FString::Printf(TEXT("walkway planks at (%.2f, %.2f)"), X, Z), Covered(Bridge, X, Z));
			}
		}
		for (double Z = -11.55; Z >= -19.45; Z -= 0.2)
		{
			for (double X = D - 4.95; X <= D + 4.95; X += 0.45)
			{
				TestTrue(FString::Printf(TEXT("platform planks at (%.2f, %.2f)"), X, Z), Covered(Deck, X, Z));
			}
		}
		int32 Moorings = 0, Pilings = 0;
		for (const FPiece& P : Ps)
		{
			FVector Mn, Mx;
			Bounds(P, Mn, Mx);
			const FVector C = (Mn + Mx) * 0.5;
			const bool bInWalk = FMath::Abs(C.X - D) <= 2.2 + 0.3 && C.Z <= 0.3 && C.Z >= -11.5 - 0.3;
			const bool bInPlat = FMath::Abs(C.X - D) <= 5.0 + 0.3 && C.Z <= -11.5 + 0.3 && C.Z >= -19.5 - 0.3;
			switch (P.Kind)
			{
			case Bridge:
				TestTrue(TEXT("bridge planks at walk height"), FMath::Abs(DeckTop(P)) <= 0.08);
				TestTrue(TEXT("bridge no wider than the walkway"), Mn.X >= D - 2.3 && Mx.X <= D + 2.3);
				break;
			case Deck:
				TestTrue(TEXT("platform planks at walk height"), FMath::Abs(DeckTop(P)) <= 0.08);
				TestTrue(TEXT("platform deck inside its footprint"), Mn.X >= D - 5.3 && Mx.X <= D + 5.3 && Mn.Z >= -19.8 && Mx.Z <= -11.2);
				break;
			case Piling:
				++Pilings;
				TestTrue(TEXT("piling under the dock"), bInWalk || bInPlat);
				TestTrue(TEXT("piling stands in the water"), Mn.Y < Tune::SEA_Y - 0.8);
				TestTrue(TEXT("piling stays under the planks"), Mx.Y <= 0.0);
				break;
			case Mooring:
				++Moorings;
				TestTrue(TEXT("mooring post at a platform corner"), FMath::Abs(FMath::Abs(C.X - D) - 4.75) < 0.6 && (FMath::Abs(C.Z + 11.75) < 0.6 || FMath::Abs(C.Z + 19.25) < 0.6));
				TestTrue(TEXT("mooring post rises 0.6-1.0 m above the deck"), Mx.Y >= 0.6 && Mx.Y <= 1.0);
				TestTrue(TEXT("mooring post stands in the water"), Mn.Y < Tune::SEA_Y);
				break;
			}
		}
		TestEqual(TEXT("four mooring posts"), Moorings, 4);
		TestTrue(TEXT("pilings under walkway and platform"), Pilings >= 8);
	}
	return true;
}

// Shore rocks sit on the bank around the waterline (not floating, not out at sea), and never on or in front of a dock
// (each rock's own x, the walkway is 4.4 m wide).
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaLookShoreRocks, "Bakunawa.Look.ShoreRocks", LookTestFlags)
bool FBakunawaLookShoreRocks::RunTest(const FString&)
{
	const TArray<Shore::FRock> Rocks = Shore::Rocks(4);
	TestTrue(TEXT("plenty of rocks"), Rocks.Num() >= 40);
	for (const Shore::FRock& R : Rocks)
	{
		const FVector& P = R.PosG;
		TestTrue(TEXT("kind in range"), R.Kind >= 0 && R.Kind < 4);
		TestTrue(FString::Printf(TEXT("rock at x %.1f on the bank band"), P.X), P.Z <= 0.3 && P.Z >= Shore::Waterline(P.X) - 0.8);
		TestTrue(FString::Printf(TEXT("rock at x %.1f bedded, not floating"), P.X), P.Y <= Shore::BankHeight(P.X, P.Z) + 0.01);
		TestTrue(FString::Printf(TEXT("rock at x %.1f bedded on its seaward side too"), P.X),
			P.Y <= Shore::BankHeight(P.X, P.Z - 0.5f * R.SizeM) + 0.01);
		for (float D : Tune::DOCK_XS)
		{
			TestTrue(FString::Printf(TEXT("rock at x %.1f clear of the dock at %.0f"), P.X, D), FMath::Abs(P.X - D) >= 2.6f + R.SizeM * 0.5f);
		}
	}
	return true;
}

// The bank's solid part: kids can stand on the sand lip and the arc's gentle top (it looks like ground), slide down
// the steep part near the water, and the follow camera stops at the sand instead of ending up behind it.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaLookBankCollision, "Bakunawa.Look.BankCollision", LookTestFlags)
bool FBakunawaLookBankCollision::RunTest(const FString&)
{
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(GetTransientPackage());
	Shore::SetupBankCollision(C);
	TestEqual(TEXT("blocks the camera"), int32(C->GetCollisionResponseToChannel(ECC_Camera)), int32(ECR_Block));
	TestEqual(TEXT("blocks kids"), int32(C->GetCollisionResponseToChannel(ECC_Pawn)), int32(ECR_Block));
	const float FloorZ = C->GetWalkableSlopeOverride().ModifyWalkableFloorZ(FMath::Cos(FMath::DegreesToRadians(44.765f)));
	for (float X = -200.0f; X <= 200.0f; X += 0.7f)
	{
		TArray<FVector2D> P;
		Shore::BankProfile(X, P);
		const double LipNz = FMath::Cos(FMath::Atan2(-P[1].Y, -P[1].X));
		TestTrue(FString::Printf(TEXT("lip walkable at x %.1f"), X), LipNz >= FloorZ);
		TestTrue(FString::Printf(TEXT("the arc's first piece walkable at x %.1f"), X),
			FMath::Cos(FMath::Atan2(P[1].Y - P[2].Y, P[1].X - P[2].X)) >= FloorZ);
		for (int32 I = 2; I < Shore::DryPoints; ++I)
		{
			if (P[I - 1].Y < -Shore::SLIDE_BELOW)
			{
				const double Nz = FMath::Cos(FMath::Atan2(P[I - 1].Y - P[I].Y, P[I - 1].X - P[I].X));
				TestTrue(FString::Printf(TEXT("slope near the water not walkable at x %.1f"), X), Nz < FloorZ - 0.03);
			}
		}
	}
	return true;
}

// A kid who slides down the bank into the water starts swimming clear of the bank's solid part (not snapped into it),
// still close enough to count as at the edge; kids reaching the water anywhere else are left where they are.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaLogicSwimEntry, "Bakunawa.Logic.SwimEntry", LookTestFlags)
bool FBakunawaLogicSwimEntry::RunTest(const FString&)
{
	for (float X = -60.0f; X <= 60.0f; X += 0.9f)
	{
		TArray<FVector2D> P;
		Shore::BankProfile(X, P);
		const double Solid = P[Shore::DryPoints - 1].X;   // the solid part's furthest reach
		for (double Z = P[1].X; Z >= Shore::Waterline(X) - 0.3; Z -= 0.1)
		{
			const FVector Q = Shore::SwimEntry(FVector(X, Tune::SEA_Y + 0.1, Z));
			TestTrue(FString::Printf(TEXT("clear of the bank at x %.1f z %.2f"), X, Z), Q.Z <= Solid - Tune::KID_RADIUS);
			TestTrue(TEXT("same x"), FMath::IsNearlyEqual(Q.X, X));
			if (FMath::Abs(X) <= 41.0f)
			{
				TestTrue(TEXT("still at the edge"), VillageGeo::AtEdge(FVector(Q.X, Tune::SEA_Y - 1.0, Q.Z)));
			}
		}
		const FVector Far(X, Tune::SEA_Y + 0.1, -4.5);
		TestTrue(TEXT("out at sea: unchanged"), Shore::SwimEntry(Far).Equals(Far));
	}
	return true;
}

// The user's Tripo palms stand around the village (option A, 2026-12-15): on the sand at both ends of the beach and
// past the camera's reach; bananas stand 3.4-4.4 m tall at the houses (the user: "the banana tree is so small",
// 2026-12-15), their leaves fading near the camera (TripoMaterials); neither takes a grove tint.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaLookPalms, "Bakunawa.Look.Palms", LookTestFlags)
bool FBakunawaLookPalms::RunTest(const FString&)
{
	int32 Palms = 0, BeachPalms = 0, BananasAtHouses = 0, Bananas = 0;
	for (const Dressing::FDressItem& It : Dressing::Layout())
	{
		const bool bPalm = Dressing::IsPalm(It.Kind), bBanana = It.Kind == Dressing::Banana;
		if (!bPalm && !bBanana)
		{
			continue;
		}
		TestEqual(TEXT("palms and bananas keep their own colours"), It.Tint, 0);
		TestTrue(TEXT("palms and bananas are plants"), Dressing::IsPlant(It.Kind) && !Dressing::IsTree(It.Kind));
		const float Tall = Dressing::Info(It.Kind).SizeM * It.Scale;
		if (bPalm)
		{
			++Palms;
			const float Canopy = 0.45f * Tall;
			TestTrue(FString::Printf(TEXT("palm at (%.1f, %.1f) past the camera's reach"), It.PosG.X, It.PosG.Z),
				FMath::Abs(It.PosG.X) >= Dressing::CAMERA_SIDE_X + Canopy || It.PosG.Z >= Dressing::CAMERA_BACK_Z + Canopy);
			BeachPalms += FMath::Abs(It.PosG.X) >= 50.0f && Ground::SandAt(It.PosG.X, It.PosG.Z) > 0.5f
				&& It.PosG.Z > Shore::LipEdge(It.PosG.X) ? 1 : 0;
		}
		else
		{
			++Bananas;
			TestTrue(FString::Printf(TEXT("banana at (%.1f, %.1f) is 3.4-5 m tall (%.2f)"), It.PosG.X, It.PosG.Z, Tall), Tall >= 3.4f && Tall <= 5.0f);
			for (int32 I = 0; I < UE_ARRAY_COUNT(Tune::HOUSE_SPOTS); ++I)
			{
				const HouseKit::FPlaced H = HouseKit::Place(I);
				const float Dx = FMath::Abs(It.PosG.X - H.Centre.X) - H.Half.X, Dz = FMath::Abs(It.PosG.Z - H.Centre.Z) - H.Half.Y;
				if (FMath::Max(Dx, Dz) < 2.5f)
				{
					++BananasAtHouses;
					TestTrue(FString::Printf(TEXT("house banana at (%.1f, %.1f) is 3.4-4.4 m tall (%.2f)"), It.PosG.X, It.PosG.Z, Tall), Tall <= 4.4f);
					break;
				}
			}
		}
	}
	TestTrue(FString::Printf(TEXT("a palm grove (%d palms)"), Palms), Palms >= 30);
	TestTrue(FString::Printf(TEXT("palms on the beach's ends (%d)"), BeachPalms), BeachPalms >= 6);
	TestTrue(FString::Printf(TEXT("bananas by the houses (%d of %d)"), BananasAtHouses, Bananas), BananasAtHouses >= 8);
	return true;
}

#endif
