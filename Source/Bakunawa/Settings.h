// The player's settings (UI pass, spec docs/superpowers/specs/2026-12-15-ui-pass-design.md "Settings"): the lane style,
// which prompts to show, the timing offset and the volume, kept in Saved/SaveGames/<Slot>_Settings.txt as key=value lines.
#pragma once

#include "CoreMinimal.h"
#include "UiKit.h"
#include "Progress.h"

/** Which glyphs the prompts show: follow the last device used, or always keyboard / controller. */
enum class EPrompts : uint8 { Auto, Keyboard, Controller };

namespace Settings
{
	inline constexpr int32 OFFSET_MAX_MS = 200;   // the timing offset's range, +-, in 10 ms steps

	struct FSettings
	{
		ELaneStyle Lane = ELaneStyle::Banig;
		EPrompts Prompts = EPrompts::Auto;
		int32 OffsetMs = 0;
		int32 VolumePct = 100;
	};

	/** The settings in a file's text. A missing, unknown or garbled value keeps its default; the offset is clamped to
	 *  +-OFFSET_MAX_MS and rounded to 10 ms, the volume clamped to 0..100. A UTF-8 BOM and CRLF are fine. */
	FSettings Parse(const FString& Text);
	/** The file's text: a header line, then lane=, prompts=, offset_ms=, volume=. */
	FString Format(const FSettings& S);
	/** The prompts word: "auto", "keyboard", "controller". */
	const TCHAR* PromptsName(EPrompts P);

	/** Saved/SaveGames/<Slot>_Settings.txt (sims use Progress::SlotFor(Sim), so a test never touches the player's). */
	FString FilePath(const FString& Slot = Progress::SLOT);
	/** The saved settings, or the defaults when there is no file. */
	FSettings Load(const FString& Slot = Progress::SLOT);
	void Save(const FSettings& S, const FString& Slot = Progress::SLOT);
}
