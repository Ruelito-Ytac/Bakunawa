// Automation tests for the pure logic core. Run: Tools/run.ps1 -Tests Bakunawa
#include "Misc/AutomationTest.h"
#include "BeatClock.h"
#include "Rhythm.h"
#include "BakunawaGame.h"
#include "BakunawaHUD.h"
#include "Tune.h"
#include "VillageGeo.h"

#if WITH_AUTOMATION_TESTS

static constexpr EAutomationTestFlags BakunawaTestFlags =
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaSmokeTest, "Bakunawa.Smoke.True", BakunawaTestFlags)
bool FBakunawaSmokeTest::RunTest(const FString&)
{
	return TestTrue(TEXT("true is true"), true);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaSpaceTest, "Bakunawa.Logic.Space", BakunawaTestFlags)
bool FBakunawaSpaceTest::RunTest(const FString&)
{
	TestEqual(TEXT("G2U maps Godot (x,y,z) to UE (-z,x,y)*100"), G2U(FVector(1, 2, -3)), FVector(300, 100, 200));
	const FVector G(4.5, -1.2, 17.25);
	TestTrue(TEXT("U2G round-trips"), U2G(G2U(G)).Equals(G, 1e-9));
	// facing the sea (Godot -Z, yaw 0) is UE yaw 0; facing Godot +X (yaw -90 deg) is UE yaw +90
	TestEqual(TEXT("yaw 0"), GYawToUYaw(0.0), 0.0);
	TestTrue(TEXT("yaw towards +X"), FMath::IsNearlyEqual(GYawToUYaw(FMath::Atan2(-1.0, 0.0)), 90.0, 1e-6));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaJudgeTest, "Bakunawa.Logic.Judge", BakunawaTestFlags)
bool FBakunawaJudgeTest::RunTest(const FString&)
{
	FBeatClock C;
	const double B5 = C.BeatTime(5);
	TestTrue(TEXT("beat 0 at 3 s, 96 BPM"), FMath::IsNearlyEqual(B5, 3.0 + 5.0 * 0.625, 1e-9));

	FJudge P = JudgeHit(C, B5 + 0.05);
	TestEqual(TEXT("+50 ms is PERFECT"), P.Word, FString(TEXT("PERFECT")));
	TestEqual(TEXT("PERFECT quality"), P.Quality, 1.0f);
	TestEqual(TEXT("judged against beat 5"), P.Beat, 5);

	FJudge G = JudgeHit(C, B5 + 0.10);
	TestEqual(TEXT("+100 ms is GOOD"), G.Word, FString(TEXT("GOOD")));
	TestEqual(TEXT("GOOD quality"), G.Quality, 0.7f);

	FJudge M = JudgeHit(C, B5 - 0.15);
	TestEqual(TEXT("-150 ms is MISS"), M.Word, FString(TEXT("MISS")));
	TestEqual(TEXT("MISS quality"), M.Quality, 0.0f);
	TestTrue(TEXT("early hits have a negative offset"), M.Offset < 0.0);

	// the same press time judges the same whatever the frame rate: judging uses timestamps only
	// window edges (just inside / just outside; exactly 70 ms rounds either way in doubles, as in the spike)
	TestEqual(TEXT("69 ms late is PERFECT"), JudgeHit(C, B5 + 0.069).Word, FString(TEXT("PERFECT")));
	TestEqual(TEXT("71 ms late is GOOD"), JudgeHit(C, B5 + 0.071).Word, FString(TEXT("GOOD")));
	TestEqual(TEXT("139 ms early is GOOD"), JudgeHit(C, B5 - 0.139).Word, FString(TEXT("GOOD")));
	TestEqual(TEXT("141 ms early is MISS"), JudgeHit(C, B5 - 0.141).Word, FString(TEXT("MISS")));

	C.NextN = 10;
	const double B10 = C.BeatTime(10);
	C.SetBpm(108.0);
	TestTrue(TEXT("tempo change keeps the next beat's time"), FMath::IsNearlyEqual(C.BeatTime(10), B10, 1e-9));
	TestTrue(TEXT("108 BPM period after it"), FMath::IsNearlyEqual(C.BeatTime(11) - C.BeatTime(10), 60.0 / 108.0, 1e-9));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaRhythmSpotTest, "Bakunawa.Logic.RhythmSpot", BakunawaTestFlags)
bool FBakunawaRhythmSpotTest::RunTest(const FString&)
{
	using namespace Rhythm;
	const FVector Door(20, 0, 11);   // far from the bell (5.5, 0, 8)
	FSpotIn In;
	In.WakeDoors = { Door };
	In.KidG = Tune::BELL_POS + FVector(2.0, 0, 1.0);
	TestEqual(TEXT("at the bell"), int32(Spot(In)), int32(ESpot::Bell));
	In.KidG = Tune::BELL_POS + FVector(2.7, 0, 0);
	TestEqual(TEXT("just past the bell"), int32(Spot(In)), int32(ESpot::None));
	In.KidG = Door + FVector(0, 0, -3.5);
	TestEqual(TEXT("at the door"), int32(Spot(In)), int32(ESpot::Door));
	In.KidG = Door + FVector(0, 0, -4.0);
	TestEqual(TEXT("just past the door"), int32(Spot(In)), int32(ESpot::None));
	In.KidG = FVector(-30, 0, 2);
	In.bCall = true;
	TestEqual(TEXT("the call, anywhere"), int32(Spot(In)), int32(ESpot::Call));
	In.bCall = false;
	In.bLesson = true;
	TestEqual(TEXT("a lesson, anywhere"), int32(Spot(In)), int32(ESpot::Lesson));
	In.bLesson = false;
	// the night village: a good beat beside an injured person heals (2026-12-15)
	In.KidG = FVector(-30, 0, 5);
	In.Injured = { FVector(-28, 0, 5) };
	TestEqual(TEXT("2 m from someone hurt: heal"), int32(Spot(In)), int32(ESpot::Heal));
	In.Injured = { FVector(-27.7, 0, 5) };
	TestEqual(TEXT("2.3 m: too far to heal"), int32(Spot(In)), int32(ESpot::None));
	In.KidG = Tune::BELL_POS + FVector(1, 0, 0);
	In.Injured = { Tune::BELL_POS + FVector(2, 0, 0) };
	TestEqual(TEXT("at the bell with someone hurt beside it: the bell"), int32(Spot(In)), int32(ESpot::Bell));
	In.KidG = Door + FVector(0, 0, -3.0);
	In.Injured = { Door + FVector(1, 0, -3.0) };
	TestEqual(TEXT("at a door with someone hurt beside you: heal"), int32(Spot(In)), int32(ESpot::Heal));
	In.Injured.Reset();
	In.bDry = false;
	In.KidG = Tune::BELL_POS;
	TestEqual(TEXT("in the sea"), int32(Spot(In)), int32(ESpot::None));
	TestTrue(TEXT("two kids both at the bell"),
		AtBell(Tune::BELL_POS + FVector(1, 0, 0), true) && AtBell(Tune::BELL_POS + FVector(-1, 0, 0), true));
	TestFalse(TEXT("a swimmer is not at the bell"), AtBell(Tune::BELL_POS, false));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaLanePosTest, "Bakunawa.Logic.LanePos", BakunawaTestFlags)
bool FBakunawaLanePosTest::RunTest(const FString&)
{
	using namespace Rhythm;
	TestEqual(TEXT("on the hit point at beat + shift"), LanePos(10.0, 10.12, 0.625, 0.12), 0.0f, 1e-4f);
	TestEqual(TEXT("enters LEAD_BEATS early"), LanePos(10.0, 10.12 - LEAD_BEATS * 0.625, 0.625, 0.12), 1.0f, 1e-4f);
	TestTrue(TEXT("past the hit point after"), LanePos(10.0, 10.3, 0.625, 0.12) < 0.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaLaneJudgeTest, "Bakunawa.Logic.LaneMatchesJudge", BakunawaTestFlags)
bool FBakunawaLaneJudgeTest::RunTest(const FString&)
{
	// a click made the moment the lane shows a circle on the hit point is judged at exactly that circle's beat time,
	// so what you see is what is judged (audio latency and the [ ] offset included)
	const ABakunawaGame* G = GetDefault<ABakunawaGame>();
	const double Judged = G->PlayerHitTime(0.0);   // the default object: clock 0, last tick at 0
	TestEqual(TEXT("the lane's shift is the judge's"), Rhythm::LanePos(Judged, G->Clock, 0.625, G->InputShift()), 0.0f, 1e-5f);
	TestTrue(TEXT("the shift includes the audio latency"), G->InputShift() > 0.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaBeatNoiseTest, "Bakunawa.Logic.BeatNoise", BakunawaTestFlags)
bool FBakunawaBeatNoiseTest::RunTest(const FString&)
{
	const float One[] = { 1.0f };
	const float Four[] = { 1.0f, 1.0f, 1.0f, 1.0f };
	TestEqual(TEXT("4 kids make 4x one kid"), Rhythm::BeatNoise(Four), 4.0f * Rhythm::BeatNoise(One));
	const float Mixed[] = { 1.0f, 0.5f };
	TestEqual(TEXT("a perfect and a good"), Rhythm::BeatNoise(Mixed), 1.5f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaMarkerTextTest, "Bakunawa.Logic.MarkerText", BakunawaTestFlags)
bool FBakunawaMarkerTextTest::RunTest(const FString&)
{
	// the gold marker over a target: nothing once a click (or Space) would pull them (the prompt names the key; the
	// user found a mouse chip and "CLICK!" over the target confusing beside it), else its name and flat distance
	TestEqual(TEXT("in reach"), ABakunawaHUD::MarkerText(TEXT("Caloy"), 3.4f, true), FString());
	TestEqual(TEXT("out of reach"), ABakunawaHUD::MarkerText(TEXT("Caloy"), 3.6f, false), FString(TEXT("Caloy  4 m")));
	TestEqual(TEXT("no name"), ABakunawaHUD::MarkerText(TEXT(""), 12.2f, false), FString(TEXT("12 m")));
	// just out of a pull's reach (3.4 m) it never reads "3 m": that looked like you should already reach them
	TestEqual(TEXT("just out of reach"), ABakunawaHUD::MarkerText(TEXT("Caloy"), Tune::PULL_R + 0.05f, false), FString(TEXT("Caloy  4 m")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaPromptTest, "Bakunawa.Logic.Prompt", BakunawaTestFlags)
bool FBakunawaPromptTest::RunTest(const FString&)
{
	// in the warmup the doors are not rhythm spots yet: nothing may send the player to bang at one (final review)
	ABakunawaGame::FPromptIn In;
	In.bWarmup = true;
	In.bAnyAsleep = true;
	In.bDoorTooSoon = true;
	const FString AtDoor = ABakunawaGame::PromptText(In);
	TestFalse(TEXT("warmup, at a door: no bang"), AtDoor.Contains(TEXT("bang"), ESearchCase::IgnoreCase));
	TestTrue(TEXT("warmup, at a door: says when"), AtDoor.Contains(TEXT("Bakunawa")));
	In.bDoorTooSoon = false;
	TestFalse(TEXT("warmup, anywhere: no bang at the door"), ABakunawaGame::PromptText(In).Contains(TEXT("bang"), ESearchCase::IgnoreCase));
	// once it has risen, a door that can be woken says so, with its progress
	ABakunawaGame::FPromptIn Bite;
	Bite.bAnyAsleep = true;
	Bite.bDoor = true;
	Bite.Progress = 2;
	Bite.Need = 5;
	TestTrue(TEXT("a wakeable door"), ABakunawaGame::PromptText(Bite).Contains(TEXT("(2/5)")));
	ABakunawaGame::FPromptIn Call;
	Call.bCall = true;
	TestFalse(TEXT("THE CALL never says together"), ABakunawaGame::PromptText(Call).Contains(TEXT("together"), ESearchCase::IgnoreCase));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaPromptNightTest, "Bakunawa.Logic.PromptNight", BakunawaTestFlags)
bool FBakunawaPromptNightTest::RunTest(const FString&)
{
	// the night village (final review): the bottom line never contradicts the tracker's objective, and says how to heal
	ABakunawaGame::FPromptIn In;
	In.bAnyAsleep = true;
	TestTrue(TEXT("unguided (the day): find houses"), ABakunawaGame::PromptText(In).Contains(TEXT("Find houses")));
	In.bGuided = true;
	TestTrue(TEXT("guided night, nothing here: no line (the tracker says what to do)"), ABakunawaGame::PromptText(In).IsEmpty());
	In.bHeal = true;
	In.HealPips = 1;
	const FString Heal = ABakunawaGame::PromptText(In);
	TestTrue(TEXT("beside someone hurt: help them up"), Heal.Contains(TEXT("help them up")));
	TestTrue(TEXT("with the beats so far"), Heal.Contains(FString::Printf(TEXT("(1/%d)"), Tune::HEAL_HITS)));
	In.bDoor = true;
	In.Progress = 2;
	In.Need = 6;
	TestTrue(TEXT("hurt beside a door: the heal first (a hit does both)"), ABakunawaGame::PromptText(In).Contains(TEXT("help them up")));
	In.bSwimming = true;
	TestTrue(TEXT("in the sea: the swim line first"), ABakunawaGame::PromptText(In).Contains(TEXT("water")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaGeoTest, "Bakunawa.Logic.Geo", BakunawaTestFlags)
bool FBakunawaGeoTest::RunTest(const FString&)
{
	const FVector A = VillageGeo::ClimbPoint(FVector(0, -1.2, -15));
	TestTrue(TEXT("swimmer by dock 0's platform climbs onto it"),
		A.Z >= -19.0 && A.Z <= -12.0 && A.X >= -4.4 && A.X <= 4.4);
	TestTrue(TEXT("swimmer off the shore climbs onto the shore"),
		VillageGeo::ClimbPoint(FVector(30, -1.2, -3)).Equals(FVector(30, 0.3, 1), 1e-6));
	TestEqual(TEXT("dock of x=20"), VillageGeo::DockOf(20.0f), 24.0f);
	TestTrue(TEXT("shore -> dock platform goes to the walkway head first"),
		VillageGeo::Waypoint(FVector(10, 0, 5), FVector(24, 0, -15)).Equals(FVector(24, 0, 2.5), 1e-6));
	TestTrue(TEXT("platform side -> shore goes back to the walkway"),
		VillageGeo::Waypoint(FVector(28, 0, -15), FVector(10, 0, 5)).Equals(FVector(24, 0, -11), 1e-6));
	return true;
}

#endif
