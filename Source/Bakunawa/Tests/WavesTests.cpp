// Drum waves (plan docs/superpowers/plans/2026-12-15-night-village.md, Task 2): every resolved beat becomes waves
// that land on the Bakunawa WAVE_FLIGHT later and push the moon back by exactly what the beat used to.
#include "Misc/AutomationTest.h"
#include "Waves.h"
#include "Tune.h"

#if WITH_AUTOMATION_TESTS

static constexpr EAutomationTestFlags WavesTestFlags =
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaWavesSumTest, "Bakunawa.Waves.SumMatchesToday", WavesTestFlags)
bool FBakunawaWavesSumTest::RunTest(const FString&)
{
	const TArray<Waves::FHitIn> Hits = {
		{ FVector(-3, 0, 6), 1.0f, false, false },
		{ Tune::BELL_POS, Tune::BELL_STRENGTH * 0.6f, true, true } };
	const TArray<Waves::FWave> W = Waves::FromBeat(Hits, 10, FVector(0, 0, 5), 100.0);
	TestEqual(TEXT("two kid waves and the village's"), W.Num(), 3);
	float Push = 0, Call = 0, Flinch = 0;
	for (const Waves::FWave& V : W)
	{
		Push += V.Push;
		Call += V.Call;
		Flinch += V.Flinch;
	}
	// ResolveBeats before the waves: KidPart = sum of hit noise, Village = Banging * VILLAGER_NOISE; the player rang
	// the bell on this beat, so the village drums BELL_LEAD louder (2026-12-16)
	const float KidPart = 1.0f + Tune::BELL_STRENGTH * 0.6f;
	const float Village = 10 * Tune::VILLAGER_NOISE * Tune::BELL_LEAD;
	TestTrue(TEXT("push"), FMath::IsNearlyEqual(Push, (KidPart + Village) * float(Tune::K_PUSH), 1e-6f));
	TestTrue(TEXT("IBALIK"), FMath::IsNearlyEqual(Call, (KidPart * float(Tune::KID_CALL_SHARE) + Village) * float(Tune::K_CALL), 1e-6f));
	TestTrue(TEXT("flinch"), FMath::IsNearlyEqual(Flinch, (KidPart + Village) * float(Tune::K_PUSH) * 20.0f, 1e-6f));
	TestTrue(TEXT("the bell hit is a bell wave from the player"), W[1].Kind == Waves::EKind::Bell && W[1].Source == Waves::ESource::Player);
	TestTrue(TEXT("the pot hit is a friend's pot wave"), W[0].Kind == Waves::EKind::Pot && W[0].Source == Waves::ESource::Friend);
	TestTrue(TEXT("the village wave starts at the crowd"), W[2].Kind == Waves::EKind::Village && W[2].From.Equals(FVector(0, 0, 5)));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaWavesNoVillageTest, "Bakunawa.Waves.NoVillageWave", WavesTestFlags)
bool FBakunawaWavesNoVillageTest::RunTest(const FString&)
{
	const TArray<Waves::FHitIn> Hits = { { FVector::ZeroVector, 1.0f, false, true } };
	const TArray<Waves::FWave> W = Waves::FromBeat(Hits, 0, FVector::ZeroVector, 0.0);
	TestEqual(TEXT("nobody drumming: no village wave"), W.Num(), 1);
	TestEqual(TEXT("no hits and nobody: nothing"), Waves::FromBeat({}, 0, FVector::ZeroVector, 0.0).Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaWavesLandTest, "Bakunawa.Waves.LandT", WavesTestFlags)
bool FBakunawaWavesLandTest::RunTest(const FString&)
{
	const TArray<Waves::FHitIn> Hits = { { FVector::ZeroVector, 1.0f, false, true }, { FVector::ZeroVector, 3.0f, true, false } };
	for (const Waves::FWave& V : Waves::FromBeat(Hits, 4, FVector::ZeroVector, 12.5))
	{
		TestTrue(TEXT("lands WAVE_FLIGHT after the beat resolves"), FMath::IsNearlyEqual(V.LandT, 12.5 + Tune::WAVE_FLIGHT, 1e-9));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaWavesArcTest, "Bakunawa.Waves.Arc", WavesTestFlags)
bool FBakunawaWavesArcTest::RunTest(const FString&)
{
	const FVector From(5, 1.2, 8), To(0, 6, -42);
	TestTrue(TEXT("starts at From"), Waves::ArcPoint(From, To, 0.0f).Equals(From, 1e-4));
	TestTrue(TEXT("ends at To"), Waves::ArcPoint(From, To, 1.0f).Equals(To, 1e-4));
	const FVector Mid = Waves::ArcPoint(From, To, 0.5f);
	// a low bow over the straight line, so the waves stay in view between the drummers and the head (2026-12-16: 14 m
	// flew them out of the top of the screen; then, the new head being high, rising to its height + 4 m still did
	// from the bell)
	const double Bow = Mid.Y - 0.5 * (From.Y + To.Y);
	TestTrue(TEXT("bows over the straight line by 2-4 m over a long flight"), Bow >= 2.0 - 1e-4 && Bow <= 4.0 + 1e-4);
	TestTrue(TEXT("straight on the ground (no swerve)"), FMath::IsNearlyEqual(Mid.X, 2.5, 1e-4) && FMath::IsNearlyEqual(Mid.Z, -17.0, 1e-4));
	const FVector High(0, 20, -42);
	bool bUnder = true;
	for (int32 I = 0; I <= 20; ++I)
	{
		bUnder &= Waves::ArcPoint(From, High, I / 20.0f).Y <= High.Y + 1e-3;
	}
	TestTrue(TEXT("a head high over the drummers: the wave rises to it from below, never over it"), bUnder);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaWavesShareTest, "Bakunawa.Waves.Share", WavesTestFlags)
bool FBakunawaWavesShareTest::RunTest(const FString&)
{
	const TArray<Waves::FHitIn> Hits = { { FVector::ZeroVector, 3.0f, true, true }, { FVector::ZeroVector, 1.0f, false, false } };
	Waves::FShare S;
	for (const Waves::FWave& V : Waves::FromBeat(Hits, 2, FVector::ZeroVector, 0.0))
	{
		S.Add(V);
	}
	TestTrue(TEXT("player"), FMath::IsNearlyEqual(S.Player, 3.0f));
	TestTrue(TEXT("friends"), FMath::IsNearlyEqual(S.Friends, 1.0f));
	// the player rang the bell on this beat: the village's lead counts as the villagers' noise
	TestTrue(TEXT("villagers"), FMath::IsNearlyEqual(S.Villagers, 2 * Tune::VILLAGER_NOISE * Tune::BELL_LEAD));
	TestTrue(TEXT("every bell wave"), FMath::IsNearlyEqual(S.Bell, 3.0f));
	TestTrue(TEXT("the player's bell"), FMath::IsNearlyEqual(S.PlayerBell, 3.0f));
	TestTrue(TEXT("total"), FMath::IsNearlyEqual(S.Total, 4.0f + 2 * Tune::VILLAGER_NOISE * Tune::BELL_LEAD));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaWavesLateTest, "Bakunawa.Waves.LateWaveDoesNothing", WavesTestFlags)
bool FBakunawaWavesLateTest::RunTest(const FString&)
{
	const TArray<Waves::FWave> W = Waves::FromBeat({ { FVector::ZeroVector, 1.0f, false, true } }, 0, FVector::ZeroVector, 0.0);
	TestTrue(TEXT("lands in the bite: pushes"), FMath::IsNearlyEqual(Waves::LandPush(W[0], true), W[0].Push));
	TestEqual(TEXT("lands after it (CALL, win, loss): nothing"), Waves::LandPush(W[0], false), 0.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaWavesChorusTest, "Bakunawa.Waves.Chorus", WavesTestFlags)
bool FBakunawaWavesChorusTest::RunTest(const FString&)
{
	// the crowd's big wave: every 4th beat (the bar), sized by how many villagers drum
	TestTrue(TEXT("beat 0 is a chorus"), Waves::ChorusBeat(0));
	TestFalse(TEXT("beat 1 is not"), Waves::ChorusBeat(1));
	TestTrue(TEXT("beat 8 is"), Waves::ChorusBeat(8));
	TestTrue(TEXT("a lone villager: 0.85"), FMath::IsNearlyEqual(Waves::ChorusScale(1), 0.85f));
	TestTrue(TEXT("ten: 1.3"), FMath::IsNearlyEqual(Waves::ChorusScale(10), 1.3f));
	TestTrue(TEXT("the whole village: 2.0"), FMath::IsNearlyEqual(Waves::ChorusScale(24), 2.0f));
	TestTrue(TEXT("never bigger"), FMath::IsNearlyEqual(Waves::ChorusScale(60), 2.0f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaWavesBellLeadTest, "Bakunawa.Waves.BellLeadsVillage", WavesTestFlags)
bool FBakunawaWavesBellLeadTest::RunTest(const FString&)
{
	// your bell on a beat leads the village: everyone drumming drums BELL_LEAD louder on it. A friend's bell or your
	// pot does not (the bell is the player's main attack; waking every house instead must not beat it)
	auto Village = [](const Waves::FHitIn& H)
	{
		const TArray<Waves::FHitIn> Hits = { H };
		for (const Waves::FWave& W : Waves::FromBeat(Hits, 10, FVector::ZeroVector, 0.0))
		{
			if (W.Kind == Waves::EKind::Village)
			{
				return W;
			}
		}
		return Waves::FWave();
	};
	const Waves::FWave Led = Village({ Tune::BELL_POS, Tune::BELL_STRENGTH, true, true });
	TestTrue(TEXT("your bell: the village drums louder"), FMath::IsNearlyEqual(Led.Noise, 10 * Tune::VILLAGER_NOISE * Tune::BELL_LEAD));
	TestTrue(TEXT("and it is marked led"), Led.bLed);
	const Waves::FWave Friend = Village({ Tune::BELL_POS, Tune::BELL_STRENGTH, true, false });
	TestTrue(TEXT("a friend's bell: as usual"), FMath::IsNearlyEqual(Friend.Noise, 10 * Tune::VILLAGER_NOISE) && !Friend.bLed);
	const Waves::FWave Pot = Village({ FVector::ZeroVector, 1.0f, false, true });
	TestTrue(TEXT("your pot: as usual"), FMath::IsNearlyEqual(Pot.Noise, 10 * Tune::VILLAGER_NOISE) && !Pot.bLed);
	TestTrue(TEXT("the lead is a real boost"), Tune::BELL_LEAD > 1.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaWavesSoundLookTest, "Bakunawa.Waves.SoundLook", WavesTestFlags)
bool FBakunawaWavesSoundLookTest::RunTest(const FString&)
{
	// a drum wave flies as nested 3D wavefronts (bands on spheres: rings head-on, ")))" side-on) broken into arcs,
	// glowing and eroding like the Free Spells pack's meshes (2026-12-16 v4: the user, "the 2D is not that good")
	using Waves::FFxLook;
	TestTrue(TEXT("at the drummer: nothing yet"), Waves::Front(0.0f, 0, 1.0f).Alpha < 0.05f);
	// but there at once, so you see it leave (the grill: fronts popped in near the head, and then none was seen on
	// the lower 60% of the path)
	TestTrue(TEXT("whole by 4% of the flight"), Waves::Front(0.04f, 0, 1.0f).Alpha >= 0.95f);
	// the near part of the path crosses most of the screen (the bell 8 m from the camera, the head 60 m): flown at
	// an even pace it was gone from there in 0.1 s; eased, it leaves slowly and still lands on its beat
	TestEqual(TEXT("the path starts at the drum"), Waves::PathAt(0.0f), 0.0f, 1e-4f);
	TestEqual(TEXT("and lands on the head on time"), Waves::PathAt(1.0f), 1.0f, 1e-4f);
	TestTrue(TEXT("a third of the flight on the first fifth of the path"), Waves::PathAt(0.35f) <= 0.2f);
	TestTrue(TEXT("always going forward"), Waves::PathAt(0.5f) > Waves::PathAt(0.4f) && Waves::PathAt(0.9f) > Waves::PathAt(0.8f));
	// a small screen floor near the drum, none from halfway: the fronts shrink into the head (a 7% floor made every
	// wave, a villager's too, a 250 px whirl bigger and brighter than the hit, v4.3 grill)
	TestEqual(TEXT("near: your wave's floor 3% of the view"), Waves::FrontFloor(0.1f, true), 0.03f, 1e-4f);
	TestEqual(TEXT("a quiet wave's half that"), Waves::FrontFloor(0.1f, false), 0.015f, 1e-4f);
	TestEqual(TEXT("none from halfway"), Waves::FrontFloor(0.5f, true), 0.0f, 1e-4f);
	TestTrue(TEXT("fading out between"), Waves::FrontFloor(0.4f, true) > 0.0f && Waves::FrontFloor(0.4f, true) < 0.03f);
	const FFxLook F0 = Waves::Front(0.5f, 0, 1.0f), F1 = Waves::Front(0.5f, 1, 1.0f), F2 = Waves::Front(0.5f, 2, 1.0f);
	// its edges wearing in the noise from 30% of the way (v4.4 grill), but whole enough mid-flight
	TestTrue(TEXT("mid-flight: the lead front shows, barely worn"), F0.Alpha >= 0.8f && F0.Erode > 0.0f && F0.Erode < 0.35f);
	TestEqual(TEXT("unworn near the drum"), Waves::Front(0.25f, 0, 1.0f).Erode, 0.0f, 1e-4f);
	// head-on, nested rings read as a target on the face (v4.4 grill): the innermost goes when the camera looks
	// down the flight within 25 degrees, leaving a ripple
	TestEqual(TEXT("head-on: the inner front gone"), Waves::HeadOnInner(FMath::Cos(FMath::DegreesToRadians(20.0f))), 0.0f, 1e-4f);
	TestEqual(TEXT("from the side: shown"), Waves::HeadOnInner(FMath::Cos(FMath::DegreesToRadians(45.0f))), 1.0f, 1e-4f);
	TestTrue(TEXT("the fronts fly together"), F0.U == 0.5f && F1.U == 0.5f && F2.U == 0.5f);
	// concentric shells, each SOUND_FRONT_STEP of the lead's radius smaller: nested like a speaker's ")))"
	TestEqual(TEXT("nested: the next SOUND_FRONT_STEP smaller"), F1.Size, (1.0f - Waves::SOUND_FRONT_STEP) * F0.Size, 1e-4f);
	TestEqual(TEXT("... and the next"), F2.Size, (1.0f - 2.0f * Waves::SOUND_FRONT_STEP) * F0.Size, 1e-4f);
	TestTrue(TEXT("clearly nested"), Waves::SOUND_FRONT_STEP >= 0.15f && Waves::SOUND_FRONT_STEP <= 0.35f);
	// ranked, not three equal rings (the grill: equal rings read as a bullseye, a hypnotic eye)
	TestTrue(TEXT("the inner ones much fainter"), F1.Alpha <= 0.6f * F0.Alpha && F2.Alpha <= 0.6f * F1.Alpha && F2.Alpha >= 0.2f);
	TestTrue(TEXT("and thinner"), F0.Width == 1.0f && F1.Width < 0.8f && F2.Width < F1.Width && F2.Width >= 0.35f);
	TestTrue(TEXT("they grow on the way"), Waves::Front(0.9f, 0, 1.0f).Size > 1.8f * Waves::Front(0.1f, 0, 1.0f).Size);
	const float Across = 2.0f * F0.Size * Waves::SOUND_FRONT_RIM;
	TestTrue(TEXT("a pot's lead ring is 2-4 m across mid-flight (before the screen floor)"), Across >= 2.0f && Across <= 4.0f);
	TestEqual(TEXT("the bell's twice a pot's"), Waves::Front(0.6f, 0, 2.0f).Size, 2.0f * Waves::Front(0.6f, 0, 1.0f).Size, 1e-4f);
	// near the head it breaks up in its noise and is gone on landing: the hit takes over (bright fronts scribbled
	// over the head, v3 shots)
	TestTrue(TEXT("breaking up as it nears the head"), Waves::Front(0.93f, 0, 1.0f).Erode > 0.4f);
	TestTrue(TEXT("gone on landing"), Waves::Front(1.0f, 0, 1.0f).Alpha < 0.05f);
	// gone just before it: up to 8 waves land on one beat, and fronts still flying there piled into a ball of
	// rings over the hit (2026-12-16 v4 shots); the hit plays alone
	TestTrue(TEXT("the fronts are gone just before the head"), Waves::Front(0.96f, 0, 1.0f).Alpha < 0.05f);
	TestTrue(TEXT("still whole three quarters of the way"), Waves::Front(0.75f, 0, 1.0f).Alpha >= 0.8f);
	TestTrue(TEXT("the mesh's band: rim and depth on a unit sphere"),
		FMath::IsNearlyEqual(Waves::SOUND_FRONT_RIM * Waves::SOUND_FRONT_RIM + Waves::SOUND_FRONT_DEPTH * Waves::SOUND_FRONT_DEPTH, 1.0f, 1e-3f));
	// as it leaves: a ring at the drum or bell, so you see your beat send it; thick, thinning as it spreads
	TestTrue(TEXT("the ring at the drum starts bright"), Waves::Source(0.0f, 1.0f).Alpha >= 0.8f);
	TestTrue(TEXT("thick, then thin"), Waves::Source(0.0f, 1.0f).Width >= 0.9f && Waves::Source(0.3f, 1.0f).Width <= 0.4f);
	TestTrue(TEXT("and spreads"), Waves::Source(0.2f, 1.0f).Size > 2.0f * Waves::Source(0.02f, 1.0f).Size);
	TestTrue(TEXT("eroding as it goes"), Waves::Source(0.3f, 1.0f).Erode > Waves::Source(0.05f, 1.0f).Erode);
	TestEqual(TEXT("gone by SOUND_SOURCE_U of the flight"), Waves::Source(Waves::SOUND_SOURCE_U, 1.0f).Alpha, 0.0f, 1e-4f);
	TestEqual(TEXT("a bell's is twice a pot's"), Waves::Source(0.1f, 2.0f).Size, 2.0f * Waves::Source(0.1f, 1.0f).Size, 1e-4f);
	TestTrue(TEXT("a pot's stays small: at most 2 m across"), Waves::Source(0.99f * Waves::SOUND_SOURCE_U, 1.0f).Size <= 2.0f);
	// the hit: a white-hot flash, a shockwave ring and its echo, all over within half a beat
	const float S = Waves::SOUND_IMPACT_SECS;
	TestTrue(TEXT("a hit is over within half a beat at the fastest tempo"), S <= 0.5f * float(60.0 / Tune::BPM_LATE) + 1e-4f);
	// a soft glare, swelling and gone fast (the grill: a rayed star read as the objective markers' icon, held on the
	// head in 4 of 12 frames)
	TestTrue(TEXT("the flash: white-hot at once"), Waves::Flash(0.0f, 1.0f).Alpha >= 0.95f);
	TestTrue(TEXT("held for its first 0.04 s"), Waves::Flash(0.04f, 1.0f).Alpha >= 0.99f);
	TestEqual(TEXT("and gone by 0.15 s"), Waves::Flash(0.15f, 1.0f).Alpha, 0.0f, 1e-4f);
	// a splat, not a disc (a white disc read as a second moon or an eye, v4.3 grill): stretched across the flight,
	// with an X glare for its first frames
	TestTrue(TEXT("stretched 1.8 to 1"), FMath::IsNearlyEqual(Waves::Flash(0.0f, 1.0f).Width, 1.0f / 1.8f, 0.01f));
	TestTrue(TEXT("an X glare at once"), Waves::Flash(0.0f, 1.0f).Rays >= 0.9f);
	TestTrue(TEXT("still there at 0.05 s"), Waves::Flash(0.05f, 1.0f).Rays > 0.2f);
	TestEqual(TEXT("gone by 0.1 s"), Waves::Flash(0.1f, 1.0f).Rays, 0.0f, 1e-4f);
	// big, to 2.5 times its first size: a third the size of the arriving fronts it read as an eye on the head (v4.4
	// grill); its sprite's glow fills about 60% of it
	TestEqual(TEXT("swelling 2.5 times over 0.1 s"), Waves::Flash(0.1f, 1.0f).Size, Waves::Flash(0.0f, 1.0f).Size * 2.5f, 0.01f);
	TestTrue(TEXT("a pot's sprite 3.5-4.5 m at first"), Waves::Flash(0.0f, 1.0f).Size >= 3.5f && Waves::Flash(0.0f, 1.0f).Size <= 4.5f);
	// stretched only when the flight is seen from the side (head-on it came out a horizontal pupil, v4.4 grill)
	TestEqual(TEXT("round when the flight comes at the camera"), Waves::FlashWidth(0.2f), 1.0f, 1e-4f);
	TestTrue(TEXT("stretched when seen from the side"), FMath::IsNearlyEqual(Waves::FlashWidth(0.8f), Waves::Flash(0.0f, 1.0f).Width, 1e-3f));
	// a friend's or a villager's wave: only a small flash (the grill: every quiet wave's hit flashed full size)
	TestTrue(TEXT("a quiet wave's hit a third of a loud one's"), Waves::SOUND_QUIET_HIT >= 0.25f && Waves::SOUND_QUIET_HIT <= 0.5f);
	const FFxLook R0 = Waves::Ring(0.0f, 0, 1.0f), R1 = Waves::Ring(0.1f, 0, 1.0f), R2 = Waves::Ring(0.2f, 0, 1.0f);
	TestTrue(TEXT("the shockwave starts small"), R0.Size < 0.3f * R2.Size);
	// but already clear of the flash's glow (60% of its sprite) and twice it by 0.05 s: hugging it, it made an eye's
	// iris (v4.4 grill), then a framed medallion (v4.5)
	TestTrue(TEXT("and clear of the flash"), R0.Size >= 1.6f * 0.6f * Waves::Flash(0.0f, 1.0f).Size);
	TestTrue(TEXT("twice its glow by 0.05 s"), Waves::Ring(0.05f, 0, 1.0f).Size >= 2.0f * 0.6f * Waves::Flash(0.05f, 1.0f).Size
		&& Waves::Ring(0.1f, 0, 1.0f).Size >= 1.3f * 0.6f * Waves::Flash(0.1f, 1.0f).Size);
	TestTrue(TEXT("a thick burst at first"), R0.Width >= 1.3f);
	TestTrue(TEXT("and goes out fast, then eases"), R1.Size > 0.6f * R2.Size);
	TestEqual(TEXT("full size by 0.25 s"), Waves::Ring(0.26f, 0, 1.0f).Size, Waves::Ring(0.25f, 0, 1.0f).Size, 1e-4f);
	// clear of the flash: at 4-5.5 m it stayed inside the flash's glow and never showed (v4.2 grill)
	TestTrue(TEXT("a pot's is 12-14 m across at full size"), R2.Size >= 12.0f && R2.Size <= 14.0f);
	TestTrue(TEXT("bright at first"), Waves::Ring(0.02f, 0, 1.0f).Alpha >= 0.8f);
	TestTrue(TEXT("still strong mid-life"), Waves::Ring(0.12f, 0, 1.0f).Alpha >= 0.6f);
	// its own shape, not another front: thick at first, thinning as it goes out (the grill: the hit rings could
	// not be told from the arriving fronts)
	// not hair at the end: over the pale sky only a faint arc of it survived (v4.3 grill)
	TestTrue(TEXT("thick at first, thinner at full size"), R0.Width >= 0.9f && R2.Width <= 0.5f && R2.Width >= 0.4f);
	TestTrue(TEXT("whole at first, breaking up as it fades"), R0.Erode < 0.05f && Waves::Ring(0.22f, 0, 1.0f).Erode > 0.3f);
	TestEqual(TEXT("gone at the end"), Waves::Ring(S, 0, 1.0f).Alpha, 0.0f, 1e-4f);
	TestEqual(TEXT("the echo waits SOUND_ECHO_SECS"), Waves::Ring(0.5f * Waves::SOUND_ECHO_SECS, 1, 1.0f).Alpha, 0.0f, 1e-4f);
	const FFxLook E = Waves::Ring(Waves::SOUND_ECHO_SECS + 0.1f, 1, 1.0f);
	TestTrue(TEXT("then follows, smaller and fainter"), E.Alpha > 0.0f && E.Size < R1.Size && E.Alpha < Waves::Ring(0.1f, 0, 1.0f).Alpha);
	TestTrue(TEXT("at half strength or less"), Waves::Ring(0.17f, 1, 1.0f).Alpha <= 0.5f * Waves::Ring(0.1f, 0, 1.0f).Alpha);
	TestEqual(TEXT("and is gone at the end too"), Waves::Ring(S, 1, 1.0f).Alpha, 0.0f, 1e-4f);
	TestEqual(TEXT("the bell's hit is twice a pot's"), Waves::Ring(0.1f, 0, 2.0f).Size, 2.0f * R1.Size, 1e-4f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaWavesSparksTest, "Bakunawa.Waves.Sparks", WavesTestFlags)
bool FBakunawaWavesSparksTest::RunTest(const FString&)
{
	// the hit throws SOUND_SPARKS streaks out all round, fast then slowing, shrinking and gone with the hit
	using Waves::FFxLook;
	const int32 N = Waves::SOUND_SPARKS;
	TestTrue(TEXT("enough to read as a burst"), N >= 10 && N <= 16);
	TArray<float> Angles;
	// thrown over the hit's first moments, not all at once (12 rays out of one point on one frame drew a sun icon
	// again, v4.3 shots)
	float FirstOut = 1.0f, LastOut = 0.0f;
	for (int32 I = 0; I < N; ++I)
	{
		FirstOut = FMath::Min(FirstOut, Waves::SparkBirth(I));
		LastOut = FMath::Max(LastOut, Waves::SparkBirth(I));
	}
	TestTrue(TEXT("staggered: the first at once, the last 30-60 ms later"), FirstOut <= 0.005f && LastOut >= 0.03f && LastOut <= 0.06f);
	for (int32 I = 0; I < N; ++I)
	{
		const float Born = Waves::SparkBirth(I);
		if (Born > 0.01f)
		{
			TestEqual(TEXT("nothing before it is thrown"), Waves::Spark(Born - 0.01f, I, 1.0f).Alpha, 0.0f, 1e-4f);
		}
		const FFxLook Early = Waves::Spark(Born + 0.02f, I, 1.0f), Mid = Waves::Spark(Born + 0.12f, I, 1.0f),
			Late = Waves::Spark(Born + 0.2f, I, 1.0f);
		TestTrue(TEXT("flies out"), Mid.Back > Early.Back && Late.Back > Mid.Back);
		TestTrue(TEXT("fast, then slowing"), Mid.Back - Early.Back > Late.Back - Mid.Back);
		TestTrue(TEXT("shrinks as it goes"), Late.Size < Early.Size);
		TestTrue(TEXT("bright at first"), Early.Alpha >= 0.8f);
		// streaks out of the hit itself (the grill: dashes 1.5-3 m out with no link to the centre read as confetti):
		// the tail at the centre, long while fast
		const FFxLook Start = Waves::Spark(Born, I, 1.0f);
		TestTrue(TEXT("its tail starts at the hit"), FMath::Abs(Start.Back - 0.5f * Start.Size) < 0.05f);
		TestTrue(TEXT("a long streak at first"), Start.Size >= 0.5f);
		TestEqual(TEXT("gone with the hit"), Waves::Spark(Waves::SOUND_IMPACT_SECS, I, 1.0f).Alpha, 0.0f, 1e-4f);
		TestTrue(TEXT("the same spark every time"), Waves::Spark(0.1f, I, 1.0f).Spin == Waves::Spark(0.1f, I, 1.0f).Spin);
		TestEqual(TEXT("the bell's flies twice as far"), Waves::Spark(Born + 0.12f, I, 2.0f).Back, 2.0f * Mid.Back, 1e-3f);
		Angles.Add(FMath::Fmod(Mid.Spin + 4.0f * PI, 2.0f * PI));
	}
	Angles.Sort();
	float Gap = 2.0f * PI - (Angles.Last() - Angles[0]);
	for (int32 I = 1; I < N; ++I)
	{
		Gap = FMath::Max(Gap, Angles[I] - Angles[I - 1]);
	}
	TestTrue(TEXT("all round: no gap much wider than an even share"), Gap < 1.6f * 2.0f * PI / float(N));
	// each its own length: equal sparks round the flash read as a daisy, a sun icon (v4 shots)
	float Shortest = 1e9f, Longest = 0.0f;
	for (int32 I = 0; I < N; ++I)
	{
		Shortest = FMath::Min(Shortest, Waves::Spark(Waves::SparkBirth(I) + 0.05f, I, 1.0f).Size);
		Longest = FMath::Max(Longest, Waves::Spark(Waves::SparkBirth(I) + 0.05f, I, 1.0f).Size);
	}
	TestTrue(TEXT("the longest at least twice the shortest"), Longest >= 2.0f * Shortest);
	// close round the head (the grill: sparks 5 m out read as shooting stars)
	for (int32 I = 0; I < N; ++I)
	{
		TestTrue(TEXT("a pot's fly 1.5-3.5 m by the end"), Waves::Spark(0.26f, I, 1.0f).Back >= 1.5f && Waves::Spark(0.26f, I, 1.0f).Back <= 3.5f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaWavesScreenGrowTest, "Bakunawa.Waves.ScreenGrow", WavesTestFlags)
bool FBakunawaWavesScreenGrowTest::RunTest(const FString&)
{
	// a wave far off still reads: it grows to at least MinSpan of the view's width (x sqrt(Scale): the bell's reads
	// bigger, not twice the screen); one nearer than that keeps its size (seen far off they were specks, 2026-12-16)
	const float Tan = 1.0f;   // a 90 degree view: 2 m wide per metre out
	const float Far = Waves::ScreenGrow(2.3f, 1.0f, 0.05f, 100.0f, Tan);
	TestEqual(TEXT("far: the lead spans MinSpan of the view"), 2.3f * Far, 0.05f * 200.0f, 1e-3f);
	TestEqual(TEXT("near: no change"), Waves::ScreenGrow(2.3f, 1.0f, 0.05f, 10.0f, Tan), 1.0f, 1e-4f);
	TestTrue(TEXT("never shrinks"), Waves::ScreenGrow(50.0f, 1.0f, 0.05f, 100.0f, Tan) == 1.0f);
	const float Bell = Waves::ScreenGrow(4.6f, 2.0f, 0.05f, 100.0f, Tan);
	TestEqual(TEXT("far: a bell's spans sqrt 2 of a pot's"), 4.6f * Bell, FMath::Sqrt(2.0f) * 2.3f * Far, 1e-3f);
	TestEqual(TEXT("behind the camera or at it: no change"), Waves::ScreenGrow(2.3f, 1.0f, 0.05f, -5.0f, Tan), 1.0f, 1e-4f);
	TestTrue(TEXT("the hit's floor is bigger than the arcs'"), Waves::SOUND_HIT_MIN_SCREEN > Waves::SOUND_ARC_MIN_SCREEN);
	// and a cap: the head swings close to the camera, and a ring 14 m across then filled a third of the screen
	TestEqual(TEXT("over the cap: shrunk to MaxSpan of the view"), Waves::ScreenShrink(12.0f, 0.3f, 10.0f, Tan), 0.5f, 1e-4f);
	TestEqual(TEXT("under it: no change"), Waves::ScreenShrink(3.0f, 0.3f, 10.0f, Tan), 1.0f, 1e-4f);
	TestEqual(TEXT("behind the camera or at it: no change"), Waves::ScreenShrink(12.0f, 0.3f, -5.0f, Tan), 1.0f, 1e-4f);
	TestTrue(TEXT("the hit's cap well over its floor"), Waves::SOUND_HIT_MAX_SCREEN >= 3.0f * Waves::SOUND_HIT_MIN_SCREEN
		&& Waves::SOUND_HIT_MAX_SCREEN <= 0.35f);
	TestTrue(TEXT("the drum ring's cap smaller"), Waves::SOUND_SOURCE_MAX_SCREEN < Waves::SOUND_HIT_MAX_SCREEN);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaWavesFrontsTest, "Bakunawa.Waves.Fronts", WavesTestFlags)
bool FBakunawaWavesFrontsTest::RunTest(const FString&)
{
	// your own wave stands out: friends' and villagers' waves draw one quiet front (up to 8 fly on one beat and full
	// glyphs stacked into a ribcage over the head, v3 shots; their nested rings into a bullseye, v4)
	TestEqual(TEXT("a loud wave: every front"), Waves::Fronts(true), Waves::SOUND_FRONTS);
	TestEqual(TEXT("a friend's or a villager's: one"), Waves::Fronts(false), 1);
	// faint: up to 8 fly on one beat (at 0.6 they filled the sky, v4.3 grill)
	TestTrue(TEXT("quiet, but still seen"), Waves::SOUND_QUIET_ALPHA >= 0.25f && Waves::SOUND_QUIET_ALPHA <= 0.45f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaWavesTopFadeTest, "Bakunawa.Waves.TopFade", WavesTestFlags)
bool FBakunawaWavesTopFadeTest::RunTest(const FString&)
{
	// the waves fade out under the boss bar and the moon readout at the top of the screen (gold on gold: the grill)
	TestEqual(TEXT("mid-screen: shown"), Waves::TopFade(0.0f), 1.0f, 1e-4f);
	// the band starts at the banner (0.84 at 16:9); the head rears to 0.55-0.7, where the waves must show (faded
	// from 0.6 they were half gone all the way along the top of their flight, v4.2 shots)
	TestEqual(TEXT("below the HUD band: shown"), Waves::TopFade(0.68f), 1.0f, 1e-4f);
	TestEqual(TEXT("in the band: gone"), Waves::TopFade(0.8f), 0.0f, 1e-4f);
	TestEqual(TEXT("off the top: gone"), Waves::TopFade(1.5f), 0.0f, 1e-4f);
	const float Mid = Waves::TopFade(0.75f);
	TestTrue(TEXT("a soft edge between"), Mid > 0.0f && Mid < 1.0f);
	TestEqual(TEXT("the bottom of the screen: shown"), Waves::TopFade(-1.0f), 1.0f, 1e-4f);
	return true;
}

#endif
