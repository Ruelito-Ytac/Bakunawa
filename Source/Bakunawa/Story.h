// Chapter 0 "Ang Ikapitong Buwan": the day's steps (pure, tested), Lola's lines, her night tips and where things
// stand. ABakunawaGame feeds FStory what happened; the HUD shows the lines, the objective and the cards.
// Godot space (metres, Y up, -Z = sea), like Tune.h.
#pragma once

#include "CoreMinimal.h"
#include "DayLook.h"

enum class EStep : uint8
{
	MorningCard, FindLola, PullBangka, Legend,
	AfternoonCard, TakePot, DrumAlong, Sabay, Wake, Torch, PullCaloy, Shadow,
	DuskCard, Done
};

/** What happened, counted from the start of the current step (the game resets its counters when a step ends). */
struct FStoryIn
{
	FVector PlayerG = FVector::ZeroVector;
	int32 Pulls = 0;          // good / perfect hits at the bangka
	int32 GoodHits = 0;       // good / perfect pot hits
	int32 SabayWithYou = 0;   // SABAY beats you were part of
	bool bWoke = false;       // the step's house woke
	bool bRelit = false;      // the doused torch is lit again
	bool bPulled = false;     // Caloy is out of the sea
	bool bSkip = false;       // skip pressed (the legend)
};

class FStory
{
public:
	EStep Step = EStep::MorningCard;
	float StepT = 0.0f;
	/** Advances at most one step; true when it did (StepT restarts at 0). */
	bool Tick(float Dt, const FStoryIn& In);
};

struct FLine
{
	const TCHAR* Tl;   // Tagalog (shown big)
	const TCHAR* En;   // English (under it)
	float Secs;
};

enum class ETip : uint8 { Rise, Slam, Roar, Tongue, Call, Lost, Win1, Win2, Win3, Count };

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
	constexpr float CARD_SECS = 3.0f;
	constexpr float LEGEND_SECS = 24.0f;
	constexpr float SHADOW_SECS = 9.0f;
	constexpr float NEAR_LOLA = 3.0f;
	constexpr int32 PULLS_NEEDED = 4;
	constexpr int32 HITS_NEEDED = 4;
	constexpr int32 SABAY_NEEDED = 2;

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

	// ---- the night ----
	/** Which of Lola's night tips were said (each once per night). */
	struct FTips
	{
		uint32 Said = 0;
		/** True the first time T is asked about, false after. */
		bool First(ETip T);
	};
	/** The win: seconds from the spit. The camera tilts up to the moon over TILT_SECS; its spots fade in after. */
	constexpr float TILT_SECS = 3.0f;
	constexpr float SPOTS_FROM = 1.5f;
	constexpr float SPOTS_SECS = 4.0f;
	/** 0..1, eased. */
	float TiltAt(float T);
	/** 0..1. */
	float SpotsAt(float T);
	/** The legend skips on Space or Enter once it has been up this long; the hit keys (click, J, K) never skip it: a
	 *  player still clicking on the beat after the last pull would skip it before it had faded in (final review). */
	constexpr float LEGEND_SKIP_AFTER = 1.0f;
	bool LegendSkipped(float StepT, bool bSkipKey, bool bHitKey);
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
