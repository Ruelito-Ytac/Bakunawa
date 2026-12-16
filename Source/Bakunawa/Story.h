// Chapter 0 "Ang Ikapitong Buwan": the day's steps (pure, tested), Lola's lines, her night tips and where things
// stand. ABakunawaGame feeds FStory what happened; the HUD shows the lines, the objective and the cards.
// Godot space (metres, Y up, -Z = sea), like Tune.h.
#pragma once

#include "CoreMinimal.h"
#include "DayLook.h"

enum class EStep : uint8
{
	MorningCard, FindLola, PullBangka, Legend,
	AfternoonCard, TakePot, DrumAlong, Bell, Wake, Torch, PullCaloy, Shadow,
	DuskCard, Lamps, Done
};

/** What happened, counted from the start of the current step (the game resets its counters when a step ends). */
struct FStoryIn
{
	FVector PlayerG = FVector::ZeroVector;
	int32 Pulls = 0;          // good / perfect hits at the bangka
	int32 GoodHits = 0;       // good / perfect pot hits
	int32 BellHits = 0;       // good / perfect bell hits
	bool bWoke = false;       // the step's house woke
	bool bRelit = false;      // the doused torch is lit again
	bool bPulled = false;     // Caloy is out of the sea
	int32 Lamps = 0;          // door lanterns lit (a good / perfect hit beside a dark one)
	bool bPagesRead = false;  // no story page of this step is up or still to come (Dialogue::FLinePlayer::PagesLeft)
};

class FStory
{
public:
	EStep Step = EStep::MorningCard;
	float StepT = 0.0f;
	/** Seconds the step's task has been met (the lamps hold on the lit village before night falls). */
	float MetT = 0.0f;
	/** Advances at most one step; true when it did (StepT restarts at 0). */
	bool Tick(float Dt, const FStoryIn& In);
};

/** A story page stops the game for a painted picture and waits to be turned; a corner line shows while you play. */
enum class ELineKind : uint8 { Corner, Page };
/** Lola's 6 portraits (StoryArt/Lola_<Face>.png); None = the narrator (the time-of-day cards). */
enum class ELolaFace : uint8 { None, Smile, Legend, Determined, Alarmed, Joy, Sad, Count };
/** The story pages' pictures (StoryArt/<Name>.png). */
enum class EStoryPic : uint8
{
	None, Card_Umaga, Card_Hapon, Card_Takipsilim, Beat_PullBangka, Beat_Caloy, Beat_Shadow,
	Legend_1_SevenMoons, Legend_2_Rises, Legend_3_Swallows, Legend_4_Noise, Legend_5_Together, Legend_6_SpatOut,
	Night_Eclipse, Night_Win, Night_Lose, Count
};

struct FLine
{
	const TCHAR* Tl;   // Tagalog (shown big)
	const TCHAR* En;   // English (under it)
	float Secs;        // a corner line shows this long; a headless run turns a page after this long
	ELineKind Kind = ELineKind::Corner;
	ELolaFace Face = ELolaFace::Smile;
	EStoryPic Pic = EStoryPic::None;   // pages only
	float NotBefore = 0.0f;            // seconds from the step's start (the day) or from the spit (the win)
};

enum class ETip : uint8 { Rise, Slam, Roar, Tongue, Call, Lost, Win1, Win2, Win3, Hurt, Healed, GoBell, MoonBell, Count };

namespace Story
{
	// the bangka lies along the beach (between the lip and the villagers' banging rows at z 4.6) and is dragged west
	// to the other boats; it stays at BANGKA_TO for the night and the match
	inline const FVector LOLA_SHORE(-11.6, 0.0, 3.2);
	inline const FVector BANGKA_FROM(-9.6, 0.0, 1.3);
	inline const FVector BANGKA_TO(-13.6, 0.0, 1.3);
	// the user's Tripo bangka: a 3 m hull, its bamboo outriggers 3.06 m across (half width = half the outrigger span)
	constexpr float BANGKA_HALF_LEN = 1.5f, BANGKA_HALF_W = 1.55f, BANGKA_YAW = 0.0f, PULL_R = 2.6f;
	inline const FVector LOLA_DRUM(-3.0, 0.0, 10.6);
	inline const FVector ANA_DRUM(-1.9, 0.0, 7.6);
	inline const FVector BEN_DRUM(1.9, 0.0, 7.6);
	// in the water clear of the bank's sand (look pass 5: the waterline moved ~0.8 m out), a pull's reach from the lip
	inline const FVector CALOY_SEA(9.0, -1.2, -3.3);
	constexpr float SHADOW_Z = -14.0f;
	constexpr float SHADOW_SECS = 9.0f;
	constexpr float NEAR_LOLA = 3.0f;
	constexpr int32 PULLS_NEEDED = 4;
	constexpr int32 HITS_NEEDED = 4;
	constexpr int32 BELL_HITS_NEEDED = 4;

	/** Lola's lines for a step, said one after another from the step's start (a card's line is the narrator's). */
	TArrayView<const FLine> Lines(EStep S);
	/** What to do now, "Tagalog · English"; empty for the cards, the legend and the shadow. */
	const TCHAR* Objective(EStep S);
	/** A title card's big word and its English ("Umaga", "Morning"); null for the other steps. */
	const TCHAR* CardTl(EStep S);
	const TCHAR* CardEn(EStep S);
	/** The light for a step: morning until the legend ends, then afternoon, dusk at the last card. */
	DayLook::ETime Light(EStep S);
	/** Where Lola stands during a step. */
	FVector LolaAt(EStep S);
	/** Lola's night tip, said the first time each thing happens. */
	FLine Tip(ETip T);
	/** The boat pull's missed-beat line. */
	FLine MissLine();

	// ---- the story pages' pictures ----
	constexpr int32 LEGEND_PAGES = 6;
	/** "Card_Umaga" ...; empty for None. */
	const TCHAR* PicName(EStoryPic P);
	/** "/Game/Bakunawa/UI/Story/T_Story_<Name>.T_Story_<Name>"; empty for None. */
	FString PicPath(EStoryPic P);
	/** "Lola_Smile" ...; empty for None. */
	const TCHAR* FaceName(ELolaFace F);
	FString FacePath(ELolaFace F);
	/** Legend_k -> k (1..LEGEND_PAGES); any other picture -> 0. */
	int32 LegendPage(EStoryPic P);
	/** Lola is painted in this picture (the bangka pull, the noise and spat-out legend pages, the night pages): her page
	 *  shows no portrait beside her, only her name ribbon. */
	bool PicShowsLola(EStoryPic P);
	/** A card's picture -> its step (whose CardTl / CardEn head the page); any other picture -> EStep::Done. */
	EStep CardStep(EStoryPic P);

	// ---- the afternoon ----
	inline const FVector DRUM(0.0, 0.0, 9.5);
	/** The wind blows out this beach torch (index into Tune::TORCH_SPOTS). */
	constexpr int32 DAY_TORCH = 2;
	/** The house to wake: the one whose door is nearest the drum. */
	int32 WakeHouse();
	/** The shadow under the water: SHADOW_SEGS dark shapes; segment 0 is the head. T in 0 .. SHADOW_SECS. */
	constexpr int32 SHADOW_SEGS = 30;
	constexpr float SHADOW_DEPTH = 2.4f;   // below the calm sea
	FVector ShadowSeg(float T, int32 I);

	// ---- the sunset (2026-12-15) ----
	/** After the dusk card you light this many door lanterns, each with a good hit on the beat beside it. */
	constexpr int32 LAMPS_NEEDED = 4;
	/** A lantern's reach: stand this close to its post (Godot metres, flat). */
	constexpr float LAMP_R = 2.2f;
	/** The last lamp lit, the village glows in the sunset this long before night falls. */
	constexpr float LAMPS_HOLD = 3.0f;
	/** The houses whose lanterns are lit (indices into Tune::HOUSE_SPOTS): the LAMPS_NEEDED nearest the drum, not the
	 *  woken house's (lit already). */
	TArray<int32> LampHouses();
	/** How far the dusk has gone toward night (0..1, DayLook::Blend) with Lit lamps lit. */
	float SunsetK(int32 Lit);
	/** Lola, when the last lamp lights. */
	FLine LampsLitLine();

	// ---- the night ----
	/** Which of Lola's night tips were said (each once per night). */
	struct FTips
	{
		uint32 Said = 0;
		/** True the first time T is asked about, false after. */
		bool First(ETip T);
		/** Was T already said? (Does not mark it.) */
		bool Told(ETip T) const;
	};
	/** Lola's tip as said tonight: the serpent's rise is a story page on the first night only (a corner line on a
	 *  retried night, so the page does not come back on every try). */
	FLine NightLine(ETip T, int32 NightsLost);
	/** The night count a restart (R) carries: a night counts once the rise was told. */
	int32 NightsForRetry(int32 NightsLost, bool bRiseTold);
	/** The reload's options for another try at the night: "day=%.1f?nights=%d". */
	FString RetryOptions(float DaySecs, int32 Nights);
	/** The win: seconds from the spit. The camera tilts up to the moon over TILT_SECS; its spots fade in after. */
	constexpr float TILT_SECS = 3.0f;
	constexpr float SPOTS_FROM = 1.5f;
	constexpr float SPOTS_SECS = 4.0f;
	/** Lola's two win pages wait for the moon's spots to fade in (seconds from the spit). */
	constexpr float WIN_PAGES_AT = SPOTS_FROM + SPOTS_SECS;
	/** 0..1, eased. */
	float TiltAt(float T);
	/** 0..1. */
	float SpotsAt(float T);
	/** After the unlock card, a sim run goes on by itself after this long. */
	constexpr float UNLOCK_SIM_SECS = 3.0f;
	/** The unlock card stays up "for good" (until Enter or a click), but a frame must still count it down: the HUD
	 *  fades a card in from its elapsed time, and a float this big cannot lose a frame. */
	constexpr float UNLOCK_CARD_SECS = 3600.0f;

	// ---- the story sim (-sim=story) ----
	/** A story sim gives up after this many lost nights. */
	constexpr int32 MAX_NIGHTS = 3;
	/** After NightsLost lost nights, is there another try? */
	bool RetryNight(int32 NightsLost);
	/** The result line's words after "SIM RESULT sim=story ": CHAPTER DONE|FAILED day=m:ss nights=N. */
	FString SimResult(bool bDone, float DaySecs, int32 Nights);
}
