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
		{ TEXT("Ngayong gabi, sisikat ang ikapitong buwan."), TEXT("Tonight, the seventh moon will rise."), 3.0f, ELineKind::Page, ELolaFace::None, EStoryPic::Card_Umaga } };
	const FLine FIND_LOLA[] = {
		{ TEXT("Apo! Halika, tulungan mo ako sa bangka!"), TEXT("Child! Come, help me with the boat!"), 3.5f } };
	const FLine PULL_BANGKA[] = {
		{ TEXT("Tulungan mo akong hilahin ang bangka sa buhangin."), TEXT("Help me pull the boat up the sand."), 3.5f, ELineKind::Page, ELolaFace::Determined, EStoryPic::Beat_PullBangka },
		{ TEXT("Hindi lakas ang kailangan, apo. Kumpas."), TEXT("It isn't strength we need, child. It's rhythm."), 3.5f, ELineKind::Page, ELolaFace::Determined, EStoryPic::Beat_PullBangka },
		{ TEXT("Hila sa bawat palo ng tambol ni Lolo!"), TEXT("Pull on every beat of Lolo's drum!"), 4.0f, ELineKind::Page, ELolaFace::Determined, EStoryPic::Beat_PullBangka } };
	const FLine LEGEND[] = {
		{ TEXT("Noong una, pito ang buwan sa langit."), TEXT("Long ago, there were seven moons in the sky."), 4.0f, ELineKind::Page, ELolaFace::Legend, EStoryPic::Legend_1_SevenMoons },
		{ TEXT("Gabi-gabi, umaahon ang Bakunawa mula sa dagat."), TEXT("Night after night, the Bakunawa rose from the sea."), 4.0f, ELineKind::Page, ELolaFace::Legend, EStoryPic::Legend_2_Rises },
		{ TEXT("Isa-isa, nilamon niya ang anim na buwan."), TEXT("One by one, it swallowed six of them."), 4.0f, ELineKind::Page, ELolaFace::Legend, EStoryPic::Legend_3_Swallows },
		{ TEXT("Nang kakainin na ang huli, nag-ingay ang buong baryo."), TEXT("When it came for the last one, the whole village made noise."), 4.0f, ELineKind::Page, ELolaFace::Legend, EStoryPic::Legend_4_Noise },
		{ TEXT("Kaldero, kampana, tambol: nag-ingay ang lahat!"), TEXT("Pots, bells, drums: everyone made noise!"), 3.5f, ELineKind::Page, ELolaFace::Legend, EStoryPic::Legend_5_Together },
		{ TEXT("Nagulat ang ahas at iniluwa ang buwan. Iyan ang buwan natin."), TEXT("The serpent took fright and spat it out. That is our moon."), 4.5f, ELineKind::Page, ELolaFace::Legend, EStoryPic::Legend_6_SpatOut } };
	const FLine AFTERNOON_CARD[] = {
		{ TEXT("Tanghali na. Tulog ang buong baryo."), TEXT("Midday. The whole village is asleep."), 3.0f, ELineKind::Page, ELolaFace::None, EStoryPic::Card_Hapon } };
	const FLine TAKE_POT[] = {
		{ TEXT("Ngayong gabi babalik ang Bakunawa. Kailangan nating maghanda."), TEXT("Tonight the Bakunawa comes back. We must get ready."), 4.0f, ELineKind::Corner, ELolaFace::Determined },
		{ TEXT("Ang kaldero mo ang magiging tambol mo mamayang gabi."), TEXT("Tonight, your pot will be your drum."), 3.5f, ELineKind::Corner, ELolaFace::Determined } };
	const FLine DRUM_ALONG[] = {
		{ TEXT("Pakinggan muna ang tambol ni Lolo, saka pumalo."), TEXT("Listen to Lolo's drum first, then strike."), 3.5f },
		{ TEXT("Huwag magmadali. Sa iisang kumpas, lumalakas tayo."), TEXT("Don't rush. On one beat, we grow strong."), 3.0f } };
	const FLine BELL[] = {
		{ TEXT("Ang kampana ang pinakamalakas. Naririnig ito ng buong baryo."), TEXT("The bell is the loudest. The whole village hears it."), 4.0f },
		{ TEXT("Isang tunog nito, gigising ang mga bahay sa paligid."), TEXT("One ring, and the houses around it wake up."), 4.0f } };
	const FLine WAKE[] = {
		{ TEXT("Tulog pa ang mga kapitbahay. Siesta!"), TEXT("The neighbours are still asleep. Siesta!"), 3.5f },
		{ TEXT("Tumayo sa may pinto at pumalo sa kumpas. Babangon din sila."), TEXT("Stand by the door and strike on the beat. They will get up."), 4.5f } };
	const FLine TORCH[] = {
		{ TEXT("Ay! Pinatay ng hangin ang sulo!"), TEXT("Oh! The wind blew the torch out!"), 3.0f, ELineKind::Corner, ELolaFace::Alarmed },
		{ TEXT("Sa dilim, natitigilan sa takot ang mga tao."), TEXT("In the dark, people freeze with fear."), 4.0f, ELineKind::Corner, ELolaFace::Alarmed } };
	const FLine PULL_CALOY[] = {
		{ TEXT("Si Caloy! Nahulog sa dagat!"), TEXT("Caloy fell into the sea!"), 3.0f, ELineKind::Page, ELolaFace::Alarmed, EStoryPic::Beat_Caloy },
		{ TEXT("Lumapit ka sa gilid at hilahin si Caloy!"), TEXT("Get to the edge and pull Caloy out!"), 3.5f, ELineKind::Page, ELolaFace::Alarmed, EStoryPic::Beat_Caloy } };
	const FLine SHADOW[] = {
		{ TEXT("Sandali... ano 'yon sa ilalim ng tubig?"), TEXT("Wait... what is that under the water?"), 3.0f, ELineKind::Corner, ELolaFace::Alarmed },
		{ TEXT("Nakita mo ba? Malapit na siya."), TEXT("Did you see it? It is close now."), 3.0f, ELineKind::Page, ELolaFace::Alarmed, EStoryPic::Beat_Shadow, Story::SHADOW_SECS },
		{ TEXT("Pagdilim, kailangan natin ang buong baryo."), TEXT("When night falls, we need the whole village."), 3.0f, ELineKind::Page, ELolaFace::Determined, EStoryPic::Beat_Shadow, Story::SHADOW_SECS } };
	const FLine DUSK_CARD[] = {
		{ TEXT("Lumulubog na ang araw..."), TEXT("The sun is going down..."), 3.0f, ELineKind::Page, ELolaFace::None, EStoryPic::Card_Takipsilim } };
	const FLine LAMPS[] = {
		{ TEXT("Dumidilim na. Sa liwanag, hindi matatakot ang baryo."), TEXT("Night is coming. With light, the village won't be afraid."), 3.5f, ELineKind::Corner, ELolaFace::Determined },
		{ TEXT("Sundan ang gintong marka, isa-isang ilaw."), TEXT("Follow the gold marker, one lamp at a time."), 3.5f, ELineKind::Corner, ELolaFace::Smile } };

	const FLine TIPS[] = {
		{ TEXT("Ayan na siya! Gisingin ang baryo: pumalo sa mga pinto!"), TEXT("There it is! Wake the village: bang on the doors!"), 4.0f, ELineKind::Page, ELolaFace::Alarmed, EStoryPic::Night_Eclipse },
		{ TEXT("Ang buntot! Lumabas sa pulang bilog!"), TEXT("The tail! Get out of the red circle!"), 3.0f, ELineKind::Corner, ELolaFace::Alarmed },
		{ TEXT("Huwag matakot sa sigaw niya! Tuloy ang ingay!"), TEXT("Don't fear its roar! Keep the noise going!"), 3.5f, ELineKind::Corner, ELolaFace::Determined },
		{ TEXT("Ang dila! Tumakbo, huwag tumigil!"), TEXT("The tongue! Run, don't stand still!"), 3.0f, ELineKind::Corner, ELolaFace::Alarmed },
		{ TEXT("Ngayon na! Lahat tayo: IBALIK!"), TEXT("Now! All of us: IBALIK!"), 3.5f, ELineKind::Corner, ELolaFace::Determined },
		{ TEXT("Nilamon niya ang buwan... Subukan natin ulit, apo."), TEXT("It swallowed the moon... Let's try again, child."), 4.0f, ELineKind::Page, ELolaFace::Sad, EStoryPic::Night_Lose },
		{ TEXT("Iniluwa niya! Iniluwa niya ang buwan!"), TEXT("It spat it out! It spat out the moon!"), 3.5f, ELineKind::Corner, ELolaFace::Joy },
		{ TEXT("Tingnan mo ang mga anino sa buwan: mga kawayan iyan."), TEXT("See the dark spots on the moon? That is the bamboo."), 4.0f, ELineKind::Page, ELolaFace::Legend, EStoryPic::Night_Win, Story::WIN_PAGES_AT },
		{ TEXT("Babalik siya. Kaya lagi tayong handa."), TEXT("It will come back. So we stay ready."), 4.5f, ELineKind::Page, ELolaFace::Smile, EStoryPic::Night_Win, Story::WIN_PAGES_AT },
		// the night village (2026-12-15): the first injury, the first heal, the first time the guidance says the bell
		{ TEXT("May nasaktan! Tumabi ka sa kanila at tumugtog: gamot ang kumpas."), TEXT("Someone is hurt! Stand by them and play: the beat heals."), 4.5f, ELineKind::Corner, ELolaFace::Alarmed },
		{ TEXT("Ayan, nakatayo na ulit. Tambol pa!"), TEXT("There, they're up again. Keep drumming!"), 3.5f, ELineKind::Corner, ELolaFace::Smile },
		{ TEXT("Gising na ang baryo! Sa kampana ka na, apo: iyon ang pinakamasakit sa kanya."), TEXT("The village is awake! To the bell, child: it hurts the Bakunawa most."), 4.5f, ELineKind::Corner, ELolaFace::Determined },
		// the moon sent you to the bell before the village was up (Guide::BellTip Moon, the user asked 2026-12-16)
		{ TEXT("Ang buwan, kalahati na lang! Iwan muna ang mga bahay: sa kampana, apo!"), TEXT("Half the moon is gone! Leave the houses: to the bell, child!"), 4.5f, ELineKind::Corner, ELolaFace::Alarmed } };
	static_assert(UE_ARRAY_COUNT(TIPS) == int32(ETip::Count), "one tip per ETip");
}

bool FStory::Tick(float Dt, const FStoryIn& In)
{
	StepT += Dt;
	bool bDone = false;
	switch (Step)
	{
	case EStep::MorningCard: case EStep::AfternoonCard: case EStep::DuskCard: bDone = true; break;   // ends on its page
	case EStep::FindLola: case EStep::TakePot: bDone = NearLola(In, Step); break;
	case EStep::PullBangka: bDone = In.Pulls >= Story::PULLS_NEEDED; break;
	case EStep::Legend: bDone = true; break;   // ends on its last page
	case EStep::DrumAlong: bDone = In.GoodHits >= Story::HITS_NEEDED; break;
	case EStep::Bell: bDone = In.BellHits >= Story::BELL_HITS_NEEDED; break;
	case EStep::Wake: bDone = In.bWoke; break;
	case EStep::Torch: bDone = In.bRelit; break;
	case EStep::PullCaloy: bDone = In.bPulled; break;
	case EStep::Shadow: bDone = StepT >= Story::SHADOW_SECS; break;
	case EStep::Lamps:
		// all lit: the village glows in the sunset a moment, then night falls
		MetT = In.Lamps >= Story::LAMPS_NEEDED ? MetT + Dt : 0.0f;
		bDone = MetT >= Story::LAMPS_HOLD;
		break;
	case EStep::Done: return false;
	}
	// a step never ends while one of its story pages is up or still to come
	if (!bDone || !In.bPagesRead)
	{
		return false;
	}
	Step = EStep(int32(Step) + 1);
	StepT = 0.0f;
	MetT = 0.0f;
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
		case EStep::Lamps: return LAMPS;
		default: return {};
		}
	}

	const TCHAR* Objective(EStep S)
	{
		switch (S)
		{
		case EStep::FindLola: return TEXT("Puntahan si Lola sa may bangka · Meet Lola by the boat");
		case EStep::PullBangka: return TEXT("Hilahin ang bangka sa pampang · Pull the boat ashore");
		case EStep::TakePot: return TEXT("Puntahan si Lola sa tambol · Meet Lola at the drum");
		case EStep::DrumAlong: return TEXT("Tumugtog kasama si Lolo · Drum along with Lolo");
		case EStep::Bell: return TEXT("Patunugin ang kampana · Ring the bell");
		case EStep::Wake: return TEXT("Gisingin ang bahay na may marka · Wake the marked house");
		case EStep::Torch: return TEXT("Sindihan muli ang sulo · Relight the torch");
		case EStep::PullCaloy: return TEXT("Iligtas si Caloy sa dagat · Save Caloy from the sea");
		case EStep::Lamps: return TEXT("Sindihan ang mga ilaw ng baryo · Light the village lamps");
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

	TArray<int32> LampHouses()
	{
		const int32 Woken = WakeHouse();
		TArray<int32> All;
		for (int32 I = 0; I < UE_ARRAY_COUNT(Tune::HOUSE_SPOTS); ++I)
		{
			if (I != Woken)
			{
				All.Add(I);
			}
		}
		All.StableSort([](int32 A, int32 B) { return FlatDist(HouseKit::LanternAt(A), DRUM) < FlatDist(HouseKit::LanternAt(B), DRUM); });
		All.SetNum(FMath::Min(All.Num(), LAMPS_NEEDED));
		return All;
	}

	float SunsetK(int32 Lit)
	{
		constexpr float DEEPEST = 0.45f;   // all lit: about halfway to night, the sun's glow still on the sea
		return DEEPEST * float(FMath::Clamp(Lit, 0, LAMPS_NEEDED)) / float(LAMPS_NEEDED);
	}

	FLine LampsLitLine()
	{
		return { TEXT("Ayan! Maliwanag na ang baryo. Handa na tayo."), TEXT("There! The village is bright. We are ready."), 3.0f,
			ELineKind::Corner, ELolaFace::Joy };
	}

	FLine MissLine()
	{
		return { TEXT("Sa kumpas, apo! Pakinggan ang tambol."), TEXT("On the beat, child! Listen to the drum."), 3.0f,
			ELineKind::Corner, ELolaFace::Smile };
	}

	const TCHAR* PicName(EStoryPic P)
	{
		switch (P)
		{
		case EStoryPic::Card_Umaga: return TEXT("Card_Umaga");
		case EStoryPic::Card_Hapon: return TEXT("Card_Hapon");
		case EStoryPic::Card_Takipsilim: return TEXT("Card_Takipsilim");
		case EStoryPic::Beat_PullBangka: return TEXT("Beat_PullBangka");
		case EStoryPic::Beat_Caloy: return TEXT("Beat_Caloy");
		case EStoryPic::Beat_Shadow: return TEXT("Beat_Shadow");
		case EStoryPic::Legend_1_SevenMoons: return TEXT("Legend_1_SevenMoons");
		case EStoryPic::Legend_2_Rises: return TEXT("Legend_2_Rises");
		case EStoryPic::Legend_3_Swallows: return TEXT("Legend_3_Swallows");
		case EStoryPic::Legend_4_Noise: return TEXT("Legend_4_Noise");
		case EStoryPic::Legend_5_Together: return TEXT("Legend_5_Together");
		case EStoryPic::Legend_6_SpatOut: return TEXT("Legend_6_SpatOut");
		case EStoryPic::Night_Eclipse: return TEXT("Night_Eclipse");
		case EStoryPic::Night_Win: return TEXT("Night_Win");
		case EStoryPic::Night_Lose: return TEXT("Night_Lose");
		default: return TEXT("");
		}
	}

	const TCHAR* FaceName(ELolaFace F)
	{
		switch (F)
		{
		case ELolaFace::Smile: return TEXT("Lola_Smile");
		case ELolaFace::Legend: return TEXT("Lola_Legend");
		case ELolaFace::Determined: return TEXT("Lola_Determined");
		case ELolaFace::Alarmed: return TEXT("Lola_Alarmed");
		case ELolaFace::Joy: return TEXT("Lola_Joy");
		case ELolaFace::Sad: return TEXT("Lola_Sad");
		default: return TEXT("");
		}
	}

	static FString StoryAsset(const TCHAR* Name)
	{
		return *Name ? FString::Printf(TEXT("/Game/Bakunawa/UI/Story/T_Story_%s.T_Story_%s"), Name, Name) : FString();
	}

	FString PicPath(EStoryPic P)
	{
		return StoryAsset(PicName(P));
	}

	FString FacePath(ELolaFace F)
	{
		return StoryAsset(FaceName(F));
	}

	bool PicShowsLola(EStoryPic P)
	{
		switch (P)
		{
		case EStoryPic::Beat_PullBangka: case EStoryPic::Legend_4_Noise: case EStoryPic::Legend_6_SpatOut:
		case EStoryPic::Night_Eclipse: case EStoryPic::Night_Win: case EStoryPic::Night_Lose:
			return true;
		default:
			return false;
		}
	}

	int32 LegendPage(EStoryPic P)
	{
		const int32 K = int32(P) - int32(EStoryPic::Legend_1_SevenMoons) + 1;
		return K >= 1 && K <= LEGEND_PAGES ? K : 0;
	}

	EStep CardStep(EStoryPic P)
	{
		switch (P)
		{
		case EStoryPic::Card_Umaga: return EStep::MorningCard;
		case EStoryPic::Card_Hapon: return EStep::AfternoonCard;
		case EStoryPic::Card_Takipsilim: return EStep::DuskCard;
		default: return EStep::Done;
		}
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

	bool FTips::Told(ETip T) const
	{
		return (Said & (1u << uint32(T))) != 0;
	}

	FLine NightLine(ETip T, int32 NightsLost)
	{
		FLine L = Tip(T);
		if (T == ETip::Rise && NightsLost > 0)
		{
			L.Kind = ELineKind::Corner;
			L.Pic = EStoryPic::None;
		}
		return L;
	}

	int32 NightsForRetry(int32 NightsLost, bool bRiseTold)
	{
		return NightsLost + (bRiseTold ? 1 : 0);
	}

	FString RetryOptions(float DaySecs, int32 Nights)
	{
		return FString::Printf(TEXT("day=%.1f?nights=%d"), DaySecs, Nights);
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
