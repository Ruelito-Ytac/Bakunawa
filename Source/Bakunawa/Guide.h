// Night guidance (docs/superpowers/specs/2026-12-15-night-village-design.md): what the player should do now. Wake
// houses until enough of the village is up, then go to the bell, the main attack; help the injured or relight a
// torch when someone near needs it. Fed to the HUD's objective line and world marker. Pure; Godot space.
#pragma once

#include "CoreMinimal.h"
#include "Tune.h"

namespace Guide
{
	enum class EGuide : uint8 { None, Call, Heal, Torch, Wake, GoBell, RingBell };

	struct FGuideIn
	{
		bool bCall = false;               // THE CALL is on
		bool bBite = false;               // the bite is on (not the warm-up or the end)
		int32 Awake = 0;                  // houses awake
		int32 Houses = 0;                 // houses in the village
		int32 Target = 0;                 // houses to wake before the bell
		float Eaten = 0.0f;               // how much of the moon is gone: from GUIDE_BELL_EATEN on, the bell before waking
		bool bBellFirst = false;          // the game's latch: the moon passed GUIDE_BELL_EATEN this night (stays bell-first)
		bool bInjured = false;            // the nearest injured person
		float InjuredDist = 0.0f;
		FVector InjuredG = FVector::ZeroVector;
		FString InjuredName;
		bool bFrozenTorch = false;        // the nearest unlit torch that leaves a family frozen in the dark
		float TorchDist = 0.0f;
		FVector TorchG = FVector::ZeroVector;
		bool bWakeDoor = false;           // the sleeping door to wake next
		FVector WakeDoorG = FVector::ZeroVector;
		bool bAtBell = false;
		FVector PlayerG = FVector::ZeroVector;
	};

	/** CALL > Heal (within GUIDE_HEAL_R) > Torch (within GUIDE_TORCH_R) > Wake (fewer than min(Target, Houses) awake
	 *  and a door to wake) > RingBell at the bell, else GoBell. None outside the bite and the CALL. */
	EGuide Pick(const FGuideIn& In);

	struct FGuideOut
	{
		EGuide Kind = EGuide::None;
		FString Objective;                // "Tagalog · English", a count as a trailing "(n/m)"
		bool bMarker = false;
		FVector MarkerG = FVector::ZeroVector;
		FString MarkerLabel;
		bool bReach = false;              // close enough to act
	};

	/** The objective text and marker for a guide. Call and None: nothing (the CALL draws its own prompt). */
	FGuideOut Describe(EGuide G, const FGuideIn& In);

	/** Lola's line as the guidance turns to the bell (GoBell): Awake once the village is up (min(Target, Houses)
	 *  awake); Moon when the moon sent you early (bBellFirst or GUIDE_BELL_EATEN gone, houses still asleep); None
	 *  otherwise (no door left to wake: nothing to explain). */
	enum class EBellTip : uint8 { None, Awake, Moon };
	EBellTip BellTip(EGuide Shown, const FGuideIn& In);

	/** What is on screen and since when. */
	struct FHold
	{
		EGuide Shown = EGuide::None;
		double Since = -100.0;
	};

	/** The guide to show: a new one replaces the shown one only after GUIDE_HOLD seconds, so it never flickers;
	 *  the CALL and None (and anything after them) switch at once. */
	EGuide Hold(FHold& H, EGuide Want, double Now);

	/** The same, but a shown guide whose target is gone (the person is up, the torch lit, no door asleep) gives way at
	 *  once. */
	EGuide Hold(FHold& H, EGuide Want, const FGuideIn& In, double Now);

	/** Whether G's target is there now (Heal: someone hurt; Torch: a torch to relight; Wake: a door asleep). */
	bool Valid(EGuide G, const FGuideIn& In);
}
