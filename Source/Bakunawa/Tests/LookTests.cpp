// Automation tests for the look: pack assets, dressing layout, animation timing.
// Run: Tools/run.ps1 -Tests -Filter Bakunawa.Look (or Bakunawa.Anim)
#include "Misc/AutomationTest.h"
#include "KidAnim.h"
#include "Look.h"
#include "Dressing.h"
#include "Tune.h"
#include "VillageGeo.h"

#if WITH_AUTOMATION_TESTS

static constexpr EAutomationTestFlags LookTestFlags =
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter;

// Every pack asset the game loads by path must exist (a typo or a moved asset shows up here, not as a grey hole).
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
		if (!K.bByHeight || Tall < 3.0f)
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

#endif
