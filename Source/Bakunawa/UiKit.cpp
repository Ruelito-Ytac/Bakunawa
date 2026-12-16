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
			// the main task (UIArt sheet 6): amber, so it leads every other marker
			{ TEXT("MainQuest"), 256, 256 }, { TEXT("MainEdge"), 256, 256 }, { TEXT("MainTrack"), 128, 128 },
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

	TArray<FSlice> NineSlice(const FBox2D& Dest, FVector2D TexSize, float MarginPx, float DestMargin)
	{
		const FVector2D Size = Dest.GetSize();
		const double Mx = FMath::Min<double>(DestMargin, Size.X * 0.5), My = FMath::Min<double>(DestMargin, Size.Y * 0.5);
		const double Xs[4] = { Dest.Min.X, Dest.Min.X + Mx, Dest.Max.X - Mx, Dest.Max.X };
		const double Ys[4] = { Dest.Min.Y, Dest.Min.Y + My, Dest.Max.Y - My, Dest.Max.Y };
		const double U = MarginPx / FMath::Max(TexSize.X, 1.0), V = MarginPx / FMath::Max(TexSize.Y, 1.0);
		const double Us[4] = { 0.0, U, 1.0 - U, 1.0 }, Vs[4] = { 0.0, V, 1.0 - V, 1.0 };
		TArray<FSlice> Out;
		Out.Reserve(9);
		for (int32 R = 0; R < 3; ++R)
		{
			for (int32 C = 0; C < 3; ++C)
			{
				Out.Add({ FBox2D(FVector2D(Xs[C], Ys[R]), FVector2D(Xs[C + 1], Ys[R + 1])), FVector2D(Us[C], Vs[R]), FVector2D(Us[C + 1], Vs[R + 1]) });
			}
		}
		return Out;
	}

	const TCHAR* LaneBase(ELaneStyle Style)
	{
		switch (Style)
		{
		case ELaneStyle::Narra: return TEXT("LaneNarra");
		case ELaneStyle::Glass: return TEXT("LaneGlass");
		default: return TEXT("LaneBanig");
		}
	}

	const TCHAR* LaneStyleName(ELaneStyle Style)
	{
		switch (Style)
		{
		case ELaneStyle::Narra: return TEXT("narra");
		case ELaneStyle::Glass: return TEXT("glass");
		default: return TEXT("banig");
		}
	}

	bool LaneStyleFrom(const FString& Name, ELaneStyle& Out)
	{
		for (ELaneStyle S : { ELaneStyle::Banig, ELaneStyle::Narra, ELaneStyle::Glass })
		{
			if (Name.TrimStartAndEnd().Equals(LaneStyleName(S), ESearchCase::IgnoreCase))
			{
				Out = S;
				return true;
			}
		}
		return false;
	}

	FLinearColor Srgb(uint32 Hex)
	{
		return FLinearColor::FromSRGBColor(FColor(uint8((Hex >> 16) & 0xFF), uint8((Hex >> 8) & 0xFF), uint8(Hex & 0xFF)));
	}
}
