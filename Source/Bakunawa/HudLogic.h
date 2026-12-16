// The HUD's pure logic (UI pass, Task 4): objective splitting, tracker titles, the off-screen marker direction and
// the boss bar's fill. No drawing here, so it is all testable.
#pragma once

#include "CoreMinimal.h"
#include "PlayMode.h"
#include "Story.h"

namespace HudLogic
{
	/** An objective as the quest tracker shows it: the Tagalog line, the English line and the gold count. */
	struct FObjective
	{
		FString Tagalog, English, Count;
	};

	/** Splits "Tagalog · English" on the first " · ". A trailing "(n/m)" (on either part) becomes Count "n/m";
	 *  otherwise the text after the last ": " of the English part is Count ("4 good hits"), and the Tagalog part's
	 *  own ": ..." count is dropped. No " · ": the whole string is English. */
	FObjective SplitObjective(const FString& Obj);

	/** The short Tagalog title of a story step ("ANG KAMPANA"), "" for steps without one (cards, the end). */
	FString StepTitle(EStep Step);

	/** The quest tracker's small-caps title: "KABANATA 0 · <step>" by day, "ANG GABI NG EKLIPSE" on the story night,
	 *  "BANTAY BUWAN" in a match, "" on the menu. */
	FString TrackerTitle(EPlayMode Mode, bool bStoryDay, EStep Step);

	/** Which way the off-screen marker points, from the target in camera space (X forward, Y right, Z up): screen
	 *  right / down, normalised. Behind the camera it always points to a side (right when dead behind), tilted at
	 *  most a quarter, so the badge never lands on the lane at the bottom. */
	FVector2D EdgeDir(const FVector& LocalCam);

	/** Where that arrow sits: from the screen centre along Dir to the frame [Inset, W - Inset] x [Inset, H - BottomInset]
	 *  of a W x H screen (the bottom keeps clear of the lane and the prompt). */
	FVector2D EdgePoint(FVector2D Dir, float W, float H, float Inset, float TopInset, float BottomInset);

	/** How full the boss bar is: what is left of the moon, clamp(1 - Eaten, 0, 1). */
	float BossFill(float Eaten);
	/** The Bakunawa's HP on the boss bar: what is left before THE CALL (IBALIK's meter read the other way). */
	float BossHp(float CallMeter);
	/** The pale "damage trail" behind the HP fill: after a hit it holds a moment, then drains down to the HP;
	 *  a heal (a failed CALL refills a little) moves it up at once. */
	struct FHpTrail
	{
		float Shown = 1.0f;
		float Hold = 0.0f;
		float LastHp = 1.0f;
		void Step(float Hp, float Dt);
	};
	/** The eaten-moon icon, one column at a time: the serpent's shadow (a disc of the moon's radius R that slides in
	 *  from the right as Eaten goes 0 -> 1) covers this half-height of the column X (-R..R) of the moon; 0 = none. */
	float MoonShadowHalf(float X, float R, float Eaten);
	/** The banner's top: under the boss bar, or under the tracker (and its toast) when the banner's band reaches over
	 *  the tracker (a long banner at 4:3 printed over the tracker's lines). */
	float BannerY(float BandLeft, const FBox2D& Tracker, float BossBottom);

	/** The keys a prompt starts with, for glyph chips: "CLICK / J sa kumpas: hila!" gives CLICK and J and returns
	 *  "sa kumpas: hila!" (a ':' right after the keys is dropped). A key is CLICK, SPACE, LMB, RMB, ESC, ENTER or TAB,
	 *  or one or two capitals / digits (J, E, RT) ending a word; keys are joined by " / ". A prompt that does not
	 *  start with a key comes back whole, with no keys. */
	FString LeadKeys(const FString& Prompt, TArray<FString>& OutKeys);
	/** The word drawn between two key chips: the keys a prompt starts with are alternatives ("CLICK / SPACE"). */
	inline const TCHAR* KEY_OR = TEXT("or");
	/** The prompt's key row: the chips with KEY_OR between them ([mouse] or [SPACE], not two chips side by side). */
	TArray<FString> KeyRow(const TArray<FString>& Keys);
	/** A world tag anchored at P (design units) is not drawn: over the pause hint (any tag), or over the boss bar or
	 *  the quest tracker (all but alerts, which still show over the bar and the tracker). */
	bool TagBlocked(FVector2D P, bool bAlert, const FBox2D& Tracker, float W);

	/** The judge word without its timing: "PERFECT  +12 ms" gives "PERFECT" (the ms shows only in Settings' test tap). */
	FString JudgeWord(const FString& Judged);

	/** The top of the night screen (design units): the quest tracker top left, its Gising row under it, the boss bar
	 *  centred (narrower on a narrow screen), the menu hint top right. None overlap, all inside [16, W - 16]. */
	struct FTopLayout { FBox2D Tracker, Boss, Gising, Menu; };
	FTopLayout TopLayout(float W);

	/** The day task's live count for the tracker, "(2/4)" (pulls, drum hits, bell hits, lamps), never past the goal;
	 *  empty for a task with no count. */
	FString DayCount(EStep Step, const FStoryIn& In);
	/** The objective with its count after the English part ("Tl · En (2/4)"), which SplitObjective takes as the count. */
	FString WithCount(const FString& Objective, const FString& Count);

	/** How a world badge (a house's Zz, a place's name, a person's name) draws while the main task's marker is up:
	 *  smaller and dimmer, so the main marker leads; whole when it stands at the main target or with no main task. */
	struct FBadgeLook { float Scale = 1.0f, Alpha = 1.0f; };
	FBadgeLook SideBadge(bool bMainOn, float DistToMainM);

	/** The main marker's light beam (design units, screen y): from under the icon down to the target's ground point,
	 *  stopped at Floor (above the lane and the prompt); false when it would be too short to read or the ground is
	 *  above the icon. */
	bool BeamSpan(float IconBottomY, float FootY, float Floor, float& OutTop, float& OutBottom);

	/** Lola's corner line: her red name ribbon on the box's top edge over the text column; the text moves down by
	 *  CORNER_NAME_GAP to clear it. */
	constexpr float CORNER_NAME_GAP = 12.0f;
	FBox2D CornerRibbon(const FBox2D& Box, const FBox2D& Text);
}
