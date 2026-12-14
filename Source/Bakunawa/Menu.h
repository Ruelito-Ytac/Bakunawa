// The title menu's items (pure; the HUD draws them, the game acts on a pick): the chapter, the match (locked until
// the chapter is done once) and three coming-soon creature cards.
#pragma once

#include "CoreMinimal.h"
#include "PlayMode.h"

namespace Menu
{
	struct FItem
	{
		FString Title;
		FString Sub;
		bool bEnabled = false;
		EPlayMode Goes = EPlayMode::Menu;
		bool bCard = false;   // a small coming-soon card along the bottom
	};

	TArray<FItem> Items(bool bChapterDone);

	/** The HUD's design height (it scales this to the window's height). */
	inline constexpr float DESIGN_H = 900.0f;

	/** Layout in HUD design units: DESIGN_H high, DesignW wide (the HUD keeps the height and lets the width follow the
	 *  window's aspect). The logo on top, the two buttons under it, the three cards along the bottom. */
	FBox2D LogoRect(float DesignW);
	FBox2D Rect(int32 Index, float DesignW);
	/** The item under P (design units), or -1. */
	int32 Hit(const FVector2D& P, float DesignW);
}
