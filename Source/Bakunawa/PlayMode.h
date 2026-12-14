// Which mode a launch (or a level reload) plays: the title menu, the chapter's day, the chapter's night, or the
// plain match (Bantay Buwan). Pure: -sim and the URL option ?mode= decide (Chapter 0 plan, Task 1).
#pragma once

#include "CoreMinimal.h"

enum class EPlayMode : uint8 { Menu, Day, Night, Match };

namespace PlayMode
{
	/** -sim=good|ok|none -> Match (balance runs never see the menu); -sim=story -> Day, or Night with ?mode=night;
	 *  -sim=menu -> the menu, then whatever ?mode= a pick reloads with (shots, checks); otherwise the URL option ("day", "night", "match"), else the Menu. */
	EPlayMode Resolve(const FString& Sim, const FString& UrlMode);

	/** The level-URL option that reopens the level in M ("mode=day", ...). */
	const TCHAR* Option(EPlayMode M);
}
