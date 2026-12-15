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
}
