// Night guidance (plan docs/superpowers/plans/2026-12-15-night-village.md, Task 3): what the player should do now:
// wake houses until enough are up, then the bell; help the injured or relight a torch when it matters more.
#include "Misc/AutomationTest.h"
#include "Guide.h"
#include "Tune.h"

#if WITH_AUTOMATION_TESTS

static constexpr EAutomationTestFlags GuideTestFlags =
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter;

namespace
{
	/** A bite with 2 of 12 houses awake, a sleeping door 6 m away, nobody hurt, every torch lit, away from the bell. */
	Guide::FGuideIn Base()
	{
		Guide::FGuideIn In;
		In.bBite = true;
		In.Awake = 2;
		In.Houses = 12;
		In.Target = 6;
		In.bWakeDoor = true;
		In.WakeDoorG = FVector(10, 0, 11);
		In.PlayerG = FVector(10, 0, 5);
		return In;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaGuidePriorityTest, "Bakunawa.Guide.Priority", GuideTestFlags)
bool FBakunawaGuidePriorityTest::RunTest(const FString&)
{
	using Guide::EGuide;
	Guide::FGuideIn In = Base();
	TestTrue(TEXT("few awake: wake the houses"), Guide::Pick(In) == EGuide::Wake);

	In.bInjured = true;
	In.InjuredDist = 13.9f;
	TestTrue(TEXT("someone hurt within 14 m: help them first"), Guide::Pick(In) == EGuide::Heal);
	In.InjuredDist = 14.1f;
	TestTrue(TEXT("hurt but far: keep waking"), Guide::Pick(In) == EGuide::Wake);
	In.bInjured = false;

	In.bFrozenTorch = true;
	In.TorchDist = 17.0f;
	TestTrue(TEXT("a family frozen in the dark: the torch"), Guide::Pick(In) == EGuide::Torch);
	In.TorchDist = 19.0f;
	TestTrue(TEXT("torch far: keep waking"), Guide::Pick(In) == EGuide::Wake);
	In.bFrozenTorch = false;

	In.bInjured = true;
	In.InjuredDist = 5.0f;
	In.bCall = true;
	TestTrue(TEXT("THE CALL beats everything"), Guide::Pick(In) == EGuide::Call);
	In.bCall = false;
	In.bInjured = false;

	In.Awake = 6;
	TestTrue(TEXT("enough awake: go to the bell"), Guide::Pick(In) == EGuide::GoBell);
	In.bAtBell = true;
	TestTrue(TEXT("at the bell: ring it"), Guide::Pick(In) == EGuide::RingBell);
	In.bAtBell = false;
	In.Awake = 3;
	In.bWakeDoor = false;
	TestTrue(TEXT("no door to wake: the bell"), Guide::Pick(In) == EGuide::GoBell);

	In.bBite = false;
	TestTrue(TEXT("no bite and no CALL (warm-up, the end): nothing"), Guide::Pick(In) == EGuide::None);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaGuideTextsTest, "Bakunawa.Guide.Texts", GuideTestFlags)
bool FBakunawaGuideTextsTest::RunTest(const FString&)
{
	using Guide::EGuide;
	Guide::FGuideIn In = Base();
	In.bInjured = true;        // the targets are there (gone ones get no marker: Guide.GoneTarget)
	In.bFrozenTorch = true;
	In.InjuredName = TEXT("Ana");
	In.InjuredG = FVector(3, 0, 6);
	In.InjuredDist = 2.0f;
	In.TorchG = FVector(-7, 0, 2.5);
	In.TorchDist = 3.0f;
	for (const EGuide G : { EGuide::Heal, EGuide::Torch, EGuide::Wake, EGuide::GoBell, EGuide::RingBell })
	{
		const Guide::FGuideOut O = Guide::Describe(G, In);
		TestTrue(FString::Printf(TEXT("guide %d is Tagalog · English"), int32(G)), O.Objective.Contains(TEXT(" · ")));
		TestTrue(FString::Printf(TEXT("guide %d has a marker"), int32(G)), O.bMarker);
	}
	TestTrue(TEXT("the wake count"), Guide::Describe(EGuide::Wake, In).Objective.EndsWith(TEXT("(2/6)")));
	const Guide::FGuideOut H = Guide::Describe(EGuide::Heal, In);
	TestEqual(TEXT("the marker names who is hurt"), H.MarkerLabel, FString(TEXT("Ana")));
	TestTrue(TEXT("on them"), H.MarkerG.Equals(In.InjuredG));
	TestTrue(TEXT("2 m: in heal reach"), H.bReach);
	TestFalse(TEXT("5 m from the door: not in wake reach"), Guide::Describe(EGuide::Wake, In).bReach);
	TestTrue(TEXT("the bell marker is the bell"), Guide::Describe(EGuide::GoBell, In).MarkerG.Equals(Tune::BELL_POS));
	TestTrue(TEXT("ringing: in reach"), Guide::Describe(EGuide::RingBell, In).bReach);
	TestTrue(TEXT("the CALL draws its own prompt"), Guide::Describe(EGuide::Call, In).Objective.IsEmpty() && !Guide::Describe(EGuide::Call, In).bMarker);
	TestTrue(TEXT("nothing: nothing"), Guide::Describe(EGuide::None, In).Objective.IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaGuideHoldTest, "Bakunawa.Guide.Hold", GuideTestFlags)
bool FBakunawaGuideHoldTest::RunTest(const FString&)
{
	using Guide::EGuide;
	Guide::FHold H;
	TestTrue(TEXT("the first objective shows at once"), Guide::Hold(H, EGuide::Wake, 0.0) == EGuide::Wake);
	TestTrue(TEXT("1.0 s later a new one waits"), Guide::Hold(H, EGuide::Heal, 1.0) == EGuide::Wake);
	TestTrue(TEXT("1.6 s later it shows"), Guide::Hold(H, EGuide::Heal, 1.6) == EGuide::Heal);
	TestTrue(TEXT("THE CALL shows at once"), Guide::Hold(H, EGuide::Call, 1.7) == EGuide::Call);
	TestTrue(TEXT("and leaves at once"), Guide::Hold(H, EGuide::None, 1.8) == EGuide::None);

	// someone hurt right at the 14 m edge flickers in and out every 0.5 s: the objective changes at most every 1.5 s
	Guide::FHold F;
	EGuide Last = Guide::Hold(F, EGuide::Wake, 10.0);
	double LastChange = 10.0;
	for (int32 I = 1; I <= 40; ++I)
	{
		const double T = 10.0 + 0.5 * I;
		const EGuide Now = Guide::Hold(F, I % 2 ? EGuide::Heal : EGuide::Wake, T);
		if (Now != Last)
		{
			TestTrue(FString::Printf(TEXT("change at %.1f s comes %.1f s after the last"), T, T - LastChange), T - LastChange >= Tune::GUIDE_HOLD - 1e-9);
			Last = Now;
			LastChange = T;
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaGuideWakeTargetTest, "Bakunawa.Guide.WakeTargetClamp", GuideTestFlags)
bool FBakunawaGuideWakeTargetTest::RunTest(const FString&)
{
	using Guide::EGuide;
	Guide::FGuideIn In = Base();
	In.Houses = 4;
	In.Awake = 1;
	TestTrue(TEXT("a target above the houses counts to the houses"), Guide::Describe(EGuide::Wake, In).Objective.EndsWith(TEXT("(1/4)")));
	In.Awake = 4;
	TestTrue(TEXT("every house awake: the bell"), Guide::Pick(In) == EGuide::GoBell);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaGuideMoonUrgencyTest, "Bakunawa.Guide.MoonUrgency", GuideTestFlags)
bool FBakunawaGuideMoonUrgencyTest::RunTest(const FString&)
{
	// half the moon gone and the houses still asleep: to the bell anyway (grill 2026-12-16: a night of bad luck kept the
	// player waking until the moon was lost, never ringing it)
	using Guide::EGuide;
	Guide::FGuideIn In = Base();
	In.Eaten = Tune::GUIDE_BELL_EATEN - 0.05f;
	TestTrue(TEXT("before it: keep waking"), Guide::Pick(In) == EGuide::Wake);
	In.Eaten = Tune::GUIDE_BELL_EATEN;
	TestTrue(TEXT("at it: go to the bell"), Guide::Pick(In) == EGuide::GoBell);
	In.bAtBell = true;
	TestTrue(TEXT("at the bell: ring it"), Guide::Pick(In) == EGuide::RingBell);
	In.bAtBell = false;
	In.bInjured = true;
	In.InjuredDist = 3.0f;
	TestTrue(TEXT("someone hurt close by still comes first"), Guide::Pick(In) == EGuide::Heal);
	TestTrue(TEXT("the threshold is mid-night"), Tune::GUIDE_BELL_EATEN > 0.3f && Tune::GUIDE_BELL_EATEN < 0.7f);
	// latched (final review): at the bell the lead pushes the moon back under the threshold; that must not send you
	// back to the doors (it flapped bell / door every 1.5 s)
	In.bInjured = false;
	In.Eaten = Tune::GUIDE_BELL_EATEN - 0.1f;
	In.bBellFirst = true;
	TestTrue(TEXT("latched: the moon back under it still says the bell"), Guide::Pick(In) == EGuide::GoBell);
	In.bBellFirst = false;
	TestTrue(TEXT("not latched: waking"), Guide::Pick(In) == EGuide::Wake);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaGuideGoneTargetTest, "Bakunawa.Guide.GoneTarget", GuideTestFlags)
bool FBakunawaGuideGoneTargetTest::RunTest(const FString&)
{
	// the shown target is gone (a friend healed them, relit the torch, the last door woke): switch at once, and never
	// point a marker at the world's origin (final review: a "Kapitbahay ... CLICK!" diamond on the beach centre)
	using Guide::EGuide;
	Guide::FGuideIn In = Base();
	In.bInjured = true;
	In.InjuredDist = 5.0f;
	In.InjuredG = FVector(12, 0, 6);
	Guide::FHold H;
	TestTrue(TEXT("shows Heal"), Guide::Hold(H, Guide::Pick(In), In, 10.0) == EGuide::Heal);
	In.bInjured = true;
	In.InjuredDist = 9.0f;
	TestTrue(TEXT("while they are there, it holds"), Guide::Hold(H, Guide::Pick(In), In, 10.1) == EGuide::Heal);
	In.bInjured = false;
	In.InjuredDist = 0.0f;
	In.InjuredG = FVector::ZeroVector;
	TestTrue(TEXT("helped up: switches at once"), Guide::Hold(H, Guide::Pick(In), In, 10.2) == EGuide::Wake);
	const Guide::FGuideOut Gone = Guide::Describe(EGuide::Heal, In);
	TestFalse(TEXT("a gone person: no marker"), Gone.bMarker);
	TestFalse(TEXT("a gone person: not in reach"), Gone.bReach);
	TestFalse(TEXT("a relit torch: no marker"), Guide::Describe(EGuide::Torch, Base()).bMarker);
	Guide::FGuideIn AllUp = Base();
	AllUp.bWakeDoor = false;
	TestFalse(TEXT("no door left: no wake marker"), Guide::Describe(EGuide::Wake, AllUp).bMarker);
	TestTrue(TEXT("a door there: its marker"), Guide::Describe(EGuide::Wake, Base()).bMarker);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaGuideBellTipTest, "Bakunawa.Guide.BellTip", GuideTestFlags)
bool FBakunawaGuideBellTipTest::RunTest(const FString&)
{
	// Lola says why the guidance turned to the bell: the village is up, or the moon is half gone (the user asked
	// 2026-12-16: the moon sent you early and the tracker only said "Go to the bell")
	using Guide::EGuide;
	using Guide::EBellTip;
	Guide::FGuideIn In = Base();
	In.Awake = 6;
	TestTrue(TEXT("the target is up: the village is awake"), Guide::BellTip(EGuide::GoBell, In) == EBellTip::Awake);
	In = Base();
	In.bBellFirst = true;
	TestTrue(TEXT("the moon sent you early: the moon line"), Guide::BellTip(EGuide::GoBell, In) == EBellTip::Moon);
	In = Base();
	In.Eaten = Tune::GUIDE_BELL_EATEN;
	TestTrue(TEXT("... the same before the latch is set"), Guide::BellTip(EGuide::GoBell, In) == EBellTip::Moon);
	In = Base();
	In.bWakeDoor = false;
	TestTrue(TEXT("no door left, moon fine: nothing to explain"), Guide::BellTip(EGuide::GoBell, In) == EBellTip::None);
	In = Base();
	In.bBellFirst = true;
	TestTrue(TEXT("at the bell: no tip"), Guide::BellTip(EGuide::RingBell, In) == EBellTip::None);
	TestTrue(TEXT("still waking: no tip"), Guide::BellTip(EGuide::Wake, Base()) == EBellTip::None);
	return true;
}

#endif
