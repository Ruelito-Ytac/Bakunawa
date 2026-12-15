// The pause menu and the Settings screen (UI pass Task 10, spec "Settings (new)"): pure navigation, layout and hit
// tests in HUD design units (DESIGN_H 900 high, W wide). The controller routes input here, the HUD draws.
#pragma once

#include "CoreMinimal.h"
#include "Settings.h"

/** One menu input, from keys, a pad or the mouse wheel. */
enum class EUiNav : uint8 { Up, Down, Left, Right, Select, Back };

namespace MenuUi
{
	// ---------------------------------------------------------------- pause
	struct FPause
	{
		int32 Sel = 0;
		bool bCanRestart = false;   // the chapter's day and a won night have no restart
	};
	enum class EPauseAct : uint8 { None, Resume, Settings, Restart, Title };

	/** "Ituloy · Resume", "Mga Setting · Settings", ("Ulitin · Restart"), "Bumalik sa Menu · Title". */
	TArray<FString> PauseItems(bool bCanRestart);
	/** What item I does. */
	EPauseAct PauseAction(int32 I, bool bCanRestart);
	/** Up / Down move (wrapping), Select does the item, Back resumes. */
	EPauseAct PauseNav(FPause& P, EUiNav Nav);
	/** Item I's rect: a column on the left. */
	FBox2D PauseRect(int32 I, float W);
	/** The item under P, or -1. */
	int32 HitPause(FVector2D P, float W, bool bCanRestart);

	// ---------------------------------------------------------------- settings
	inline constexpr int32 ROW_LANE = 0, ROW_PROMPTS = 1, ROW_TIMING = 2, ROW_VOLUME = 3, ROWS = 4;
	struct FSettingsUi
	{
		int32 Row = 0;
	};
	/** Up / Down pick a row (wrapping); Left / Right change its value (lane and prompts wrap, the offset moves 10 ms
	 *  within +-200, the volume 10% within 0..100); Select is Right; Back returns true (close). */
	bool SettingsNav(FSettingsUi& Ui, Settings::FSettings& S, EUiNav Nav);
	/** A click at P: picks the row under it and sets the value under it (a lane card, a prompts segment, a point on a
	 *  slider). True if a setting changed. */
	bool SettingsClick(FSettingsUi& Ui, Settings::FSettings& S, FVector2D P, float W);

	FBox2D SettingsPanel(float W);
	FBox2D SettingsRow(int32 I, float W);
	/** Where a row's control starts (right of the labels). */
	float SettingsControlX(float W);
	/** Lane card I (A, B, C) on the lane row. */
	FBox2D LaneCard(int32 I, float W);
	/** Prompts segment I (Auto, Keyboard & mouse, Controller). */
	FBox2D PromptSeg(int32 I, float W);
	/** The slider track of the timing or volume row. */
	FBox2D Slider(int32 Row, float W);
	/** The row under P, or -1. */
	int32 HitSettings(FVector2D P, float W);

	/** What a left click does: a menu's (the title, the unlock card, the pause menu, Settings), a beat, or only taking
	 *  the mouse back (not captured, or the first click after a resume: the web refuses the pointer lock an Esc asked
	 *  for, so that click must not count as a beat). */
	enum class EClick : uint8 { Menu, Beat, CaptureOnly };
	EClick ClickRole(bool bMenuOrCard, bool bCaptured, bool bResumeArmed);

	/** The gear at the title menu's top right (opens Settings). */
	FBox2D GearRect(float W);
}
