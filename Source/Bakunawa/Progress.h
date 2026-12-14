// The one thing the game remembers between runs: Chapter 0 is finished (Bantay Buwan unlocked). A tiny text file in
// Saved/SaveGames (not a USaveGame: the engine's loader hits a fatal assert on a corrupt .sav). A missing, unreadable
// or garbled file reads as "not finished".
#pragma once

#include "CoreMinimal.h"

namespace Progress
{
	inline const TCHAR* const SLOT = TEXT("Bakunawa");

	/** Saved/SaveGames/<Slot>.txt */
	FString FilePath(const FString& Slot = SLOT);
	bool ChapterDone(const FString& Slot = SLOT);
	void SetChapterDone(bool bDone, const FString& Slot = SLOT);
}
