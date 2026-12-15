// Which device the player is using and how to name its buttons (UI pass Task 11, spec "Controller"): the prompts,
// key hints and chips follow the last device touched (or the Settings choice).
#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "Settings.h"

enum class EDevice : uint8 { KeyboardMouse, Pad };
/** What a prompt asks for. */
enum class EAction : uint8 { Bang, JumpPull, Pause, Back, Select, Free };

namespace Glyphs
{
	/** The device after an input: a pad button, or a stick past 0.25 -> Pad; a key or mouse button -> KeyboardMouse;
	 *  a mouse move (EKeys::Mouse2D, AnalogAbs = its length in pixels) only past 4 px; anything else keeps Cur. */
	EDevice Track(EDevice Cur, const FKey& Key, float AnalogAbs);
	/** The device the prompts show: the Settings choice, or the last one used on Auto. */
	EDevice Effective(EPrompts Setting, EDevice Last);

	struct FGlyph
	{
		const TCHAR* Kit;   // KeyCap, Mouse, PadRound or PadTrigger
		FString Label;
	};
	/** The buttons for an action: Bang = LMB + J / X + RT, JumpPull = Space / A, Pause = Esc / Menu, Back = Esc / B,
	 *  Select = Enter / A, Free = Esc / (none). */
	TArray<FGlyph> For(EAction A, EDevice D);
	/** The same as words for a prompt's start: "CLICK / J", "SPACE", "ESC" / "X / RT", "A", "MENU". */
	FString Words(EAction A, EDevice D);
	/** A line with its keyboard and mouse names said for the device: for a pad "CLICK / J" becomes "X / RT",
	 *  "CLICK / SPACE" and "SPACE" become "A", "(J / click)" becomes "(X / RT)" and so on; for the keyboard the line is
	 *  unchanged. */
	FString ForDevice(const FString& Line, EDevice D);
	/** A pad button as its keyboard twin (FKey() when it does nothing there): the D-pad the arrows, A Enter in menus
	 *  (Space in play: the caller takes A in play itself), B Esc in menus only, X / RT the beat (J), Menu Esc, Y S on
	 *  the title and R on the end screen only (never in play: it sits next to X). */
	FKey PadTwin(const FKey& Raw, bool bUiOpen, bool bTitle, bool bEnded);
	/** The kit picture for a chip naming Key on device D. */
	const TCHAR* ChipKit(const FString& Key, EDevice D);
}
