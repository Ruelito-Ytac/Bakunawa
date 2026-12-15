// The living village at night (plan docs/superpowers/plans/2026-12-15-night-village.md, Task 1): injuries, healing,
// the dodge out of a red circle, drifting between stand spots.
#include "Misc/AutomationTest.h"
#include "Village.h"
#include "HouseKit.h"
#include "Tune.h"

#if WITH_AUTOMATION_TESTS

static constexpr EAutomationTestFlags VillageTestFlags =
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaVillageInjuryTest, "Bakunawa.Village.Injury", VillageTestFlags)
bool FBakunawaVillageInjuryTest::RunTest(const FString&)
{
	Village::FInjury I;
	TestFalse(TEXT("healing nobody does nothing"), Village::HealHit(I));
	TestEqual(TEXT("no pips on nobody"), I.Pips, 0);
	Village::Hurt(I);
	TestTrue(TEXT("hurt"), I.bOn);
	TestFalse(TEXT("one good beat is not enough"), Village::HealHit(I));
	TestEqual(TEXT("one pip"), I.Pips, 1);
	TestTrue(TEXT("two good beats heal"), Village::HealHit(I));
	TestFalse(TEXT("healed = no longer hurt"), I.bOn);

	Village::Hurt(I);
	TestEqual(TEXT("a new injury starts at 0 pips"), I.Pips, 0);
	TestFalse(TEXT("still down at 24.9 s"), Village::TickInjury(I, 24.9f));
	TestTrue(TEXT("up by themselves at 25 s"), Village::TickInjury(I, 0.2f));
	TestFalse(TEXT("up = no longer hurt"), I.bOn);
	TestFalse(TEXT("ticking a healthy person does nothing"), Village::TickInjury(I, 30.0f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaVillageHealAfterRecoverTest, "Bakunawa.Village.HealAfterRecover", VillageTestFlags)
bool FBakunawaVillageHealAfterRecoverTest::RunTest(const FString&)
{
	Village::FInjury I;
	Village::Hurt(I);
	TestTrue(TEXT("got up alone"), Village::TickInjury(I, Tune::INJURY_SECS + 0.1f));
	TestFalse(TEXT("a heal on the same beat counts nothing"), Village::HealHit(I));
	TestEqual(TEXT("and adds no pip"), I.Pips, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaVillageDodgeTest, "Bakunawa.Village.Dodge", VillageTestFlags)
bool FBakunawaVillageDodgeTest::RunTest(const FString&)
{
	const FVector C(0, 0, 12);
	TestTrue(TEXT("5.9 m from the centre: dodge"), Village::ShouldDodge(C + FVector(5.9, 0, 0), C, false, false));
	TestFalse(TEXT("6.1 m: safe"), Village::ShouldDodge(C + FVector(6.1, 0, 0), C, false, false));
	TestFalse(TEXT("frozen in the dark: no dodge"), Village::ShouldDodge(C + FVector(2, 0, 0), C, true, false));
	TestFalse(TEXT("injured: no dodge"), Village::ShouldDodge(C + FVector(2, 0, 0), C, false, true));
	TestTrue(TEXT("5.4 m: caught"), Village::Caught(C + FVector(0, 0, 5.4), C));
	TestFalse(TEXT("5.6 m: missed"), Village::Caught(C + FVector(0, 0, 5.6), C));
	TestTrue(TEXT("height does not matter"), Village::Caught(C + FVector(1, 3, 0), C));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaVillageDodgeTargetTest, "Bakunawa.Village.DodgeTarget", VillageTestFlags)
bool FBakunawaVillageDodgeTargetTest::RunTest(const FString&)
{
	const FVector C(0, 0, 5);   // the open shore walk: no house in 8 m along x or +z
	const FVector Out = Village::DodgeTarget(C + FVector(3, 0, 0), C, FVector(0, 0, 1));
	TestTrue(TEXT("SLAM_R + DODGE_OUT from the centre"), FMath::IsNearlyEqual(FlatDist(Out, C), Tune::SLAM_R + Tune::DODGE_OUT, 0.01f));
	TestTrue(TEXT("along +x, away from the centre"), Out.X > 6.9 && FMath::Abs(Out.Z - 5.0) < 0.01);
	const FVector Mid = Village::DodgeTarget(C, C, FVector(0, 0, 1));
	TestTrue(TEXT("at the centre: the fallback way"), Mid.Z > 11.9 && FMath::Abs(Mid.X) < 0.01);
	const FVector Wall(4, 0, 12);   // straight on runs into the house at (10, 14): turn, never into the wall
	TestFalse(TEXT("a blocked way turns off the house"), HouseKit::InFootprint(Village::DodgeTarget(Wall + FVector(3, 0, 0), Wall, FVector(0, 0, 1)), 0.4f));
	const FVector Shore = Village::DodgeTarget(FVector(0, 0, 1), FVector(0, 0, 2), FVector(0, 0, 1));
	TestTrue(TEXT("never into the sea"), Shore.Z >= 1.6);
	for (double X = -36.0; X <= 36.0; X += 4.0)
	{
		for (double Z = 3.0; Z <= 30.0; Z += 4.0)
		{
			const FVector Sc(X, 0, Z);
			const FVector P = Village::DodgeTarget(Sc + FVector(1, 0, 1), Sc, FVector(0, 0, 1));
			const FString Tag = FString::Printf(TEXT("slam at (%.0f,%.0f)"), X, Z);
			TestFalse(Tag + TEXT(": not inside a house"), HouseKit::InFootprint(P, 0.4f));
			TestTrue(Tag + TEXT(": in bounds"), P.X >= -40.0 && P.X <= 40.0 && P.Z >= 1.6 && P.Z <= 34.0);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaVillageDelaysTest, "Bakunawa.Village.Delays", VillageTestFlags)
bool FBakunawaVillageDelaysTest::RunTest(const FString&)
{
	// the mapping, against the Tune range (the balance grill moves the ranges; 2026-12-16)
	TestTrue(TEXT("fastest reaction"), FMath::IsNearlyEqual(Village::ReactDelay(0.0f), Tune::DODGE_REACT_MIN));
	TestTrue(TEXT("slowest reaction"), FMath::IsNearlyEqual(Village::ReactDelay(1.0f), Tune::DODGE_REACT_MAX));
	TestTrue(TEXT("half way"), FMath::IsNearlyEqual(Village::ReactDelay(0.5f), 0.5f * (Tune::DODGE_REACT_MIN + Tune::DODGE_REACT_MAX)));
	TestTrue(TEXT("out of range is clamped"), FMath::IsNearlyEqual(Village::ReactDelay(2.0f), Tune::DODGE_REACT_MAX));
	TestTrue(TEXT("shortest stay"), FMath::IsNearlyEqual(Village::DriftDelay(0.0f), Tune::DRIFT_MIN));
	TestTrue(TEXT("longest stay"), FMath::IsNearlyEqual(Village::DriftDelay(1.0f), Tune::DRIFT_MAX));
	TestTrue(TEXT("a villager reacts before the slam lands"), Tune::DODGE_REACT_MAX < Tune::SLAM_TELE);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaVillagePickSpotTest, "Bakunawa.Village.PickSpot", VillageTestFlags)
bool FBakunawaVillagePickSpotTest::RunTest(const FString&)
{
	const TArray<FVector> Spots = { FVector(0, 0, 5), FVector(3, 0, 5), FVector(6, 0, 5), FVector(30, 0, 5) };
	const TArray<bool> AllTaken = { true, true, true, true };
	const TArray<bool> Free = { false, true, false, false };
	TestEqual(TEXT("all taken"), Village::PickSpot(Spots, AllTaken, FVector(0, 0, 5), 8.0f, 0.5f), -1);
	TestEqual(TEXT("all too far"), Village::PickSpot(Spots, Free, FVector(-40, 0, 5), 8.0f, 0.5f), -1);
	for (float U : { 0.0f, 0.3f, 0.6f, 0.999f })
	{
		const int32 I = Village::PickSpot(Spots, Free, FVector(1, 0, 5), 8.0f, U);
		TestTrue(FString::Printf(TEXT("U %.3f: a free spot in reach"), U), I == 0 || I == 2);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaVillageStandSpotsTest, "Bakunawa.Village.StandSpots", VillageTestFlags)
bool FBakunawaVillageStandSpotsTest::RunTest(const FString&)
{
	const TArray<FVector> S = Village::StandSpots();
	TestTrue(FString::Printf(TEXT("more than today's 48 (%d)"), S.Num()), S.Num() > 48);
	int32 Inland = 0;
	for (int32 I = 0; I < S.Num(); ++I)
	{
		const FVector& P = S[I];
		const FString Tag = FString::Printf(TEXT("spot %d (%.1f,%.1f)"), I, P.X, P.Z);
		bool bLit = false;
		for (const FVector& T : Tune::TORCH_SPOTS)
		{
			bLit |= FlatDist(P, T) < Tune::TORCH_LIGHT_R - 1.0f;
		}
		TestTrue(Tag + TEXT(" is in a torch's light"), bLit);
		TestFalse(Tag + TEXT(" is clear of the houses"), HouseKit::InFootprint(P, 0.6f));
		for (int32 J = I + 1; J < S.Num(); ++J)
		{
			if (FlatDist(P, S[J]) < 1.4f)
			{
				AddError(FString::Printf(TEXT("%s and spot %d are %.2f m apart"), *Tag, J, FlatDist(P, S[J])));
			}
		}
		Inland += P.Z > 9.0 ? 1 : 0;
	}
	TestTrue(FString::Printf(TEXT("some spots off the shore rows (%d)"), Inland), Inland >= 6);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaVillageInjuredNotDryTest, "Bakunawa.Village.InjuredNotDry", VillageTestFlags)
bool FBakunawaVillageInjuredNotDryTest::RunTest(const FString&)
{
	// THE CALL needs min(CALL_NEED_KIDS, kids who can drum): a friend down hurt cannot, or the CALL is unwinnable
	const TArray<bool> Dry = { true, true, true, false };
	const TArray<bool> Hurt = { false, true, false, false };
	TestEqual(TEXT("dry and not hurt"), Village::ActiveCount(Dry, Hurt), 2);
	TestEqual(TEXT("nobody hurt: the dry ones"), Village::ActiveCount(Dry, { false, false, false, false }), 3);
	TestEqual(TEXT("a hurt kid in the sea counts once (not at all)"), Village::ActiveCount({ false }, { true }), 0);
	return true;
}

#endif
