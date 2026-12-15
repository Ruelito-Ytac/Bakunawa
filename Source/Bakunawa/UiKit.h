// The UI art kit (UI pass, spec docs/superpowers/specs/2026-12-15-ui-pass-design.md "The art kit"): ChatGPT-made,
// grilled pictures in UIArt/, imported by Tools/make_assets.py step "ui" as /Game/Bakunawa/UI/Kit/T_UI_<Name>.
#pragma once

#include "CoreMinimal.h"

namespace UiKit
{
	/** One kit picture: its name (UIArt/<Name>.png) and its import size in pixels. */
	struct FAsset
	{
		const TCHAR* Name;
		int32 W, H;
	};

	/** Every kit picture, in the spec's order. */
	TConstArrayView<FAsset> All();

	/** The texture's object path, /Game/Bakunawa/UI/Kit/T_UI_<Name>.T_UI_<Name>. */
	FString Path(const TCHAR* Name);

	/** One piece of a 9-slice: where it goes and which part of the texture it shows. */
	struct FSlice
	{
		FBox2D Dest;
		FVector2D UV0, UV1;
	};

	/** A 9-slice of a TexSize picture into Dest, row-major (top-left first): the corners keep MarginPx of the picture
	 *  and are DestMargin big on screen, the edges and the middle stretch. A Dest smaller than two margins shrinks the
	 *  corners to half of it each and leaves the middle row / column zero wide. Always 9 pieces. */
	TArray<FSlice> NineSlice(const FBox2D& Dest, FVector2D TexSize, float MarginPx, float DestMargin);
}
