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
	TestTrue(TEXT("rises above both ends"), Mid.Y >= From.Y && Mid.Y >= To.Y);
	// a low skim over the sea, so the waves stay in view between the drummers and the head (2026-12-16: 14 m flew
	// them out of the top of the screen)
	TestTrue(TEXT("no higher than 4 m over the higher end"), Mid.Y <= FMath::Max(From.Y, To.Y) + 4.0 + 1e-4);
	TestTrue(TEXT("still lifts off: at least 2 m over a long flight"), Mid.Y >= FMath::Max(From.Y, To.Y) + 2.0 - 1e-4);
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
	// a drum wave reads as sound: a soft core with a short train of rings that grow as they fly, and a ring burst on the
	// head when it lands (2026-12-16: the flat unlit orbs read as pale discs on the web, which has no bloom)
	using Waves::FRingLook;
	TestTrue(TEXT("at the drummer: no glare in front of the camera (core)"), Waves::Core(0.02f, 1.0f).Alpha < 0.3f);
	TestTrue(TEXT("at the drummer: no glare (head ring)"), Waves::Ring(0.02f, 0, 1.0f).Alpha < 0.3f);
	TestTrue(TEXT("mid-flight: the core shows"), Waves::Core(0.5f, 1.0f).Alpha >= 0.8f);
	TestTrue(TEXT("mid-flight: the head ring shows"), Waves::Ring(0.5f, 0, 1.0f).Alpha >= 0.8f);
	const FRingLook R0 = Waves::Ring(0.5f, 0, 1.0f), R1 = Waves::Ring(0.5f, 1, 1.0f), R2 = Waves::Ring(0.5f, 2, 1.0f);
	TestTrue(TEXT("a train: each ring behind the one before"), R0.U > R1.U && R1.U > R2.U);
	TestTrue(TEXT("the rings behind are smaller"), R0.Radius > R1.Radius && R1.Radius > R2.Radius);
	TestTrue(TEXT("and fainter"), R0.Alpha > R1.Alpha && R1.Alpha > R2.Alpha);
	TestTrue(TEXT("the last ring not out yet at the start"), Waves::Ring(0.03f, Waves::SOUND_RINGS - 1, 1.0f).Alpha == 0.0f);
	TestTrue(TEXT("rings grow on the way"), Waves::Ring(0.9f, 0, 1.0f).Radius > 2.0f * Waves::Ring(0.2f, 0, 1.0f).Radius);
	TestTrue(TEXT("the line is thinner than the ring"), Waves::Ring(0.5f, 0, 1.0f).Width < 0.25f * Waves::Ring(0.5f, 0, 1.0f).Radius);
	TestEqual(TEXT("the bell's waves are twice a pot's"), Waves::Ring(0.6f, 0, 2.0f).Radius, 2.0f * Waves::Ring(0.6f, 0, 1.0f).Radius, 1e-4f);
	TestTrue(TEXT("the core is smaller than the head ring"), Waves::Core(0.8f, 1.0f).Radius < Waves::Ring(0.8f, 0, 1.0f).Radius);
	// the hit: a ring burst on the head, big against a head this size, gone in SOUND_IMPACT_SECS
	const FRingLook I0 = Waves::Impact(0.0f, 1.0f), I1 = Waves::Impact(0.5f * Waves::SOUND_IMPACT_SECS, 1.0f);
	TestTrue(TEXT("the hit starts bright"), I0.Alpha >= 0.8f);
	TestTrue(TEXT("and spreads"), I1.Radius > I0.Radius && I0.Radius >= 2.0f);
	TestTrue(TEXT("and fades"), I1.Alpha < I0.Alpha);
	TestEqual(TEXT("gone at the end"), Waves::Impact(Waves::SOUND_IMPACT_SECS, 1.0f).Alpha, 0.0f, 1e-4f);
	return true;
}

#endif
