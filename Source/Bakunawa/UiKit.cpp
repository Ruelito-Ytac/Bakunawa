#include "UiKit.h"

namespace UiKit
{
	namespace
	{
		// Sizes are the spec's import sizes; Parchment, Ribbon and SunArrow (story page art, not sized in the spec)
		// follow the panel / plaque / glyph sizes. WarnEnd is 256x64, not the spec's 512x64: the ornament came out
		// about 3.4:1, so a 512-wide picture would be mostly empty.
		const FAsset Kit[] = {
			// notes and the hit ring
			{ TEXT("NoteCapiz"), 256, 256 }, { TEXT("NoteAccent"), 256, 256 }, { TEXT("NoteCall"), 256, 256 },
			{ TEXT("Gong"), 256, 256 },
			// lane bases (9-sliced capsules) and the end plaque
			{ TEXT("LaneBanig"), 1024, 128 }, { TEXT("LaneNarra"), 1024, 128 }, { TEXT("LaneGlass"), 1024, 128 },
			{ TEXT("LanePlaque"), 256, 128 },
			// quest marker
			{ TEXT("QuestDiamond"), 256, 256 }, { TEXT("EdgeBadge"), 256, 256 },
			// bars
			{ TEXT("BossFrame"), 1024, 96 }, { TEXT("BossEaten"), 512, 64 }, { TEXT("BellEmblem"), 256, 256 },
			{ TEXT("BellRing"), 256, 256 },
			// panels
			{ TEXT("PanelGlass"), 512, 512 }, { TEXT("Parchment"), 512, 512 }, { TEXT("Ribbon"), 512, 128 },
			{ TEXT("SunArrow"), 128, 128 }, { TEXT("PortraitRing"), 256, 256 }, { TEXT("ZzBadge"), 128, 128 },
			{ TEXT("WarnEnd"), 256, 64 },
			// input glyph blanks (the game draws the letters)
			{ TEXT("KeyCap"), 128, 128 }, { TEXT("Mouse"), 128, 128 }, { TEXT("PadRound"), 128, 128 },
			{ TEXT("PadTrigger"), 128, 128 },
			// small icons
			{ TEXT("IconHouse"), 128, 128 }, { TEXT("IconBell"), 128, 128 }, { TEXT("IconGear"), 128, 128 },
			{ TEXT("IconMoon"), 128, 128 },
		};
	}

	TConstArrayView<FAsset> All() { return MakeArrayView(Kit); }

	FString Path(const TCHAR* Name) { return FString::Printf(TEXT("/Game/Bakunawa/UI/Kit/T_UI_%s.T_UI_%s"), Name, Name); }
}
