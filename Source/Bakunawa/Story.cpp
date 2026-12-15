#include "Story.h"
#include "HouseKit.h"
#include "Tune.h"

namespace
{
	bool NearLola(const FStoryIn& In, EStep S)
	{
		const FVector D = In.PlayerG - Story::LolaAt(S);
		return FVector2D(D.X, D.Z).Size() <= Story::NEAR_LOLA;
	}

	// ---- Lola's lines (a card's line is the narrator's) ----
	const FLine MORNING_CARD[] = {
		{ TEXT("Ngayong gabi, sisikat ang ikapitong buwan."), TEXT("Tonight, the seventh moon will rise."), 3.0f } };
	const FLine FIND_LOLA[] = {
		{ TEXT("Apo! Dito ako, sa may bangka!"), TEXT("Child! Over here, by the boat!"), 3.5f } };
	const FLine PULL_BANGKA[] = {
		{ TEXT("Tulungan mo akong hilahin ang bangka sa buhangin."), TEXT("Help me pull the boat up the sand."), 3.5f },
		{ TEXT("Hindi lakas ang kailangan, apo. Kumpas."), TEXT("It isn't strength we need, child. It's rhythm."), 3.5f },
		{ TEXT("Hila sa bawat palo ng tambol ni Lolo!"), TEXT("Pull on every beat of Lolo's drum!"), 4.0f } };
	const FLine LEGEND[] = {
		{ TEXT("Noong una, pito ang buwan sa langit."), TEXT("Long ago, there were seven moons in the sky."), 4.0f },
		{ TEXT("Gabi-gabi, umaahon ang Bakunawa mula sa dagat."), TEXT("Night after night, the Bakunawa rose from the sea."), 4.0f },
		{ TEXT("Isa-isa, nilamon niya ang anim na buwan."), TEXT("One by one, it swallowed six of them."), 4.0f },
		{ TEXT("Nang kakainin na ang huli, nag-ingay ang buong baryo."), TEXT("When it came for the last one, the whole village made noise."), 4.0f },
		{ TEXT("Kaldero, kampana, tambol: nag-ingay ang lahat!"), TEXT("Pots, bells, drums: everyone made noise!"), 3.5f },
		{ TEXT("Nagulat ang ahas at iniluwa ang buwan. Iyan ang buwan natin."), TEXT("The serpent took fright and spat it out. That is our moon."), 4.5f } };
	const FLine AFTERNOON_CARD[] = {
		{ TEXT("Tanghali na. Tulog ang buong baryo."), TEXT("Midday. The whole village is asleep."), 3.0f } };
	const FLine TAKE_POT[] = {
		{ TEXT("Ngayong gabi babalik ang Bakunawa. Kailangan nating maghanda."), TEXT("Tonight the Bakunawa comes back. We must get ready."), 4.0f },
		{ TEXT("Kunin mo ang kaldero mo at lumapit sa tambol."), TEXT("Take your pot and come to the drum."), 3.5f } };
	const FLine DRUM_ALONG[] = {
		{ TEXT("Pukpukin ang kaldero sa kumpas ng tambol."), TEXT("Bang your pot to the drum's beat."), 3.5f },
		{ TEXT("Huwag magmadali. Pakinggan si Lolo."), TEXT("Don't rush. Listen to Lolo."), 3.0f } };
	const FLine BELL[] = {
		{ TEXT("Ang kampana ang pinakamalakas. Naririnig ito ng buong baryo."), TEXT("The bell is the loudest. The whole village hears it."), 4.0f },
		{ TEXT("Patunugin mo sa kumpas. Ginigising nito ang mga bahay sa paligid."), TEXT("Ring it on the beat. It wakes the houses around it."), 4.0f } };
	const FLine WAKE[] = {
		{ TEXT("Tulog pa ang mga kapitbahay. Siesta!"), TEXT("The neighbours are still asleep. Siesta!"), 3.5f },
		{ TEXT("Pumalo sa pinto nila, sa kumpas, para magising sila."), TEXT("Bang at their door, on the beat, to wake them."), 4.0f } };
	const FLine TORCH[] = {
		{ TEXT("Ay! Pinatay ng hangin ang sulo!"), TEXT("Oh! The wind blew the torch out!"), 3.0f },
		{ TEXT("Sa dilim, natitigilan sa takot ang mga tao. Sindihan mo!"), TEXT("In the dark, people freeze with fear. Light it again!"), 4.0f } };
	const FLine PULL_CALOY[] = {
		{ TEXT("Si Caloy! Nahulog sa dagat!"), TEXT("Caloy fell into the sea!"), 3.0f },
		{ TEXT("Lumapit ka sa gilid at hilahin si Caloy!"), TEXT("Get to the edge and pull Caloy out!"), 3.5f } };
	const FLine SHADOW[] = {
		{ TEXT("Sandali... ano 'yon sa ilalim ng tubig?"), TEXT("Wait... what is that under the water?"), 3.0f },
		{ TEXT("Nakita mo ba? Malapit na siya."), TEXT("Did you see it? It is close now."), 3.0f },
		{ TEXT("Pagdilim, kailangan natin ang buong baryo."), TEXT("When night falls, we need the whole village."), 3.0f } };
	const FLine DUSK_CARD[] = {
		{ TEXT("Lumulubog na ang araw..."), TEXT("The sun is going down..."), 3.0f } };

	const FLine TIPS[] = {
		{ TEXT("Ayan na siya! Gisingin ang baryo: pumalo sa mga pinto!"), TEXT("There it is! Wake the village: bang on the doors!"), 4.0f },
		{ TEXT("Ang buntot! Lumabas sa pulang bilog!"), TEXT("The tail! Get out of the red circle!"), 3.0f },
		{ TEXT("Huwag matakot sa sigaw niya! Tuloy ang ingay!"), TEXT("Don't fear its roar! Keep the noise going!"), 3.5f },
		{ TEXT("Ang dila! Tumakbo, huwag tumigil!"), TEXT("The tongue! Run, don't stand still!"), 3.0f },
		{ TEXT("Ngayon na! Lahat tayo: IBALIK!"), TEXT("Now! All of us: IBALIK!"), 3.5f },
		{ TEXT("Nilamon niya ang buwan... Subukan natin ulit, apo."), TEXT("It swallowed the moon... Let's try again, child."), 4.0f },
		{ TEXT("Iniluwa niya! Iniluwa niya ang buwan!"), TEXT("It spat it out! It spat out the moon!"), 3.5f },
		{ TEXT("Tingnan mo ang mga anino sa buwan: mga kawayan iyan."), TEXT("See the dark spots on the moon? That is the bamboo."), 4.0f },
		{ TEXT("Babalik siya. Kaya lagi tayong handa."), TEXT("It will come back. So we stay ready."), 4.5f } };
	static_assert(UE_ARRAY_COUNT(TIPS) == int32(ETip::Count), "one tip per ETip");
}

bool FStory::Tick(float Dt, const FStoryIn& In)
{
	StepT += Dt;
	bool bDone = false;
	switch (Step)
	{
	case EStep::MorningCard: case EStep::AfternoonCard: case EStep::DuskCard: bDone = StepT >= Story::CARD_SECS; break;
	case EStep::FindLola: case EStep::TakePot: bDone = NearLola(In, Step); break;
	case EStep::PullBangka: bDone = In.Pulls >= Story::PULLS_NEEDED; break;
	case EStep::Legend: bDone = In.bSkip || StepT >= Story::LEGEND_SECS; break;
	case EStep::DrumAlong: bDone = In.GoodHits >= Story::HITS_NEEDED; break;
	case EStep::Bell: bDone = In.BellHits >= Story::BELL_HITS_NEEDED; break;
	case EStep::Wake: bDone = In.bWoke; break;
	case EStep::Torch: bDone = In.bRelit; break;
	case EStep::PullCaloy: bDone = In.bPulled; break;
	case EStep::Shadow: bDone = StepT >= Story::SHADOW_SECS; break;
	case EStep::Done: return false;
	}
	if (!bDone)
	{
		return false;
	}
	Step = EStep(int32(Step) + 1);
	StepT = 0.0f;
	return true;
}

namespace Story
{
	TArrayView<const FLine> Lines(EStep S)
	{
		switch (S)
		{
		case EStep::MorningCard: return MORNING_CARD;
		case EStep::FindLola: return FIND_LOLA;
		case EStep::PullBangka: return PULL_BANGKA;
		case EStep::Legend: return LEGEND;
		case EStep::AfternoonCard: return AFTERNOON_CARD;
		case EStep::TakePot: return TAKE_POT;
		case EStep::DrumAlong: return DRUM_ALONG;
		case EStep::Bell: return BELL;
		case EStep::Wake: return WAKE;
		case EStep::Torch: return TORCH;
		case EStep::PullCaloy: return PULL_CALOY;
		case EStep::Shadow: return SHADOW;
		case EStep::DuskCard: return DUSK_CARD;
		default: return {};
		}
	}

	const TCHAR* Objective(EStep S)
	{
		switch (S)
		{
		case EStep::FindLola: return TEXT("Puntahan si Lola sa dalampasigan · Go to Lola on the beach");
		case EStep::PullBangka: return TEXT("Hilahin ang bangka sa kumpas (J / click) · Pull the boat on the beat (J / click)");
		case EStep::TakePot: return TEXT("Puntahan si Lola sa tambol · Go to Lola at the drum");
		case EStep::DrumAlong: return TEXT("Pumalo sa kumpas: 4 na tama · Hit on the beat: 4 good hits");
		case EStep::Bell: return TEXT("Patunugin ang kampana sa kumpas: 4 na tama · Ring the bell on the beat: 4 good hits");
		case EStep::Wake: return TEXT("Gisingin ang bahay na may marka · Wake the marked house");
		case EStep::Torch: return TEXT("Sindihan ang sulo · Relight the torch");
		case EStep::PullCaloy: return TEXT("Hilahin si Caloy mula sa dagat · Pull Caloy out of the sea");
		default: return TEXT("");
		}
	}

	const TCHAR* CardTl(EStep S)
	{
		switch (S)
		{
		case EStep::MorningCard: return TEXT("Umaga");
		case EStep::AfternoonCard: return TEXT("Hapon");
		case EStep::DuskCard: return TEXT("Takipsilim");
		default: return nullptr;
		}
	}

	const TCHAR* CardEn(EStep S)
	{
		switch (S)
		{
		case EStep::MorningCard: return TEXT("Morning");
		case EStep::AfternoonCard: return TEXT("Afternoon");
		case EStep::DuskCard: return TEXT("Dusk");
		default: return nullptr;
		}
	}

	DayLook::ETime Light(EStep S)
	{
		if (S <= EStep::Legend)
		{
			return DayLook::ETime::Morning;
		}
		return S <= EStep::Shadow ? DayLook::ETime::Afternoon : DayLook::ETime::Dusk;
	}

	FVector LolaAt(EStep S)
	{
		return S <= EStep::Legend ? LOLA_SHORE : LOLA_DRUM;
	}

	FLine Tip(ETip T)
	{
		return TIPS[FMath::Clamp(int32(T), 0, int32(ETip::Count) - 1)];
	}

	int32 WakeHouse()
	{
		int32 Best = 0;
		for (int32 I = 1; I < UE_ARRAY_COUNT(Tune::HOUSE_SPOTS); ++I)
		{
			if (FlatDist(HouseKit::Place(I).Door, DRUM) < FlatDist(HouseKit::Place(Best).Door, DRUM))
			{
				Best = I;
			}
		}
		return Best;
	}

	bool FTips::First(ETip T)
	{
		const uint32 Bit = 1u << uint32(T);
		const bool bFirst = (Said & Bit) == 0;
		Said |= Bit;
		return bFirst;
	}

	float TiltAt(float T)
	{
		const float U = FMath::Clamp(T / TILT_SECS, 0.0f, 1.0f);
		return U * U * (3.0f - 2.0f * U);
	}

	float SpotsAt(float T)
	{
		return FMath::Clamp((T - SPOTS_FROM) / SPOTS_SECS, 0.0f, 1.0f);
	}

	bool LegendSkipped(float StepT, bool bSkipKey, bool bHitKey)
	{
		return bSkipKey && StepT >= LEGEND_SKIP_AFTER;   // bHitKey never skips: it is only here to say so
	}

	bool RetryNight(int32 NightsLost)
	{
		return NightsLost < MAX_NIGHTS;
	}

	FString SimResult(bool bDone, float DaySecs, int32 Nights)
	{
		const int32 S = FMath::FloorToInt(DaySecs);
		return FString::Printf(TEXT("CHAPTER %s day=%d:%02d nights=%d"), bDone ? TEXT("DONE") : TEXT("FAILED"), S / 60, S % 60, Nights);
	}

	FVector ShadowSeg(float T, int32 I)
	{
		// the head crosses the bay at a steady speed; the body follows the same wavy line behind it
		const float HeadX = -80.0f + 160.0f * FMath::Clamp(T / SHADOW_SECS, 0.0f, 1.0f);
		const float X = HeadX - 1.6f * I;
		return FVector(X, Tune::SEA_Y - SHADOW_DEPTH + 0.3f * FMath::Sin(0.13f * X), SHADOW_Z + 2.0f * FMath::Sin(0.09f * X));
	}
}
