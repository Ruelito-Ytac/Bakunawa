#include "Menu.h"

namespace Menu
{
	TArray<FItem> Items(bool bChapterDone)
	{
		TArray<FItem> Out;
		Out.Add({ TEXT("Kabanata 0 · Ang Ikapitong Buwan"), TEXT("Ang kuwento · The story (~6 min)"), true, EPlayMode::Day, false });
		Out.Add({ TEXT("Bantay Buwan"),
			bChapterDone ? FString(TEXT("Laro · The match: wake the village, save the moon")) : FString(TEXT("Tapusin muna ang Kabanata 0 · Finish Kabanata 0 first")),
			bChapterDone, EPlayMode::Match, false });
		for (const TCHAR* Name : { TEXT("Manananggal"), TEXT("Tikbalang"), TEXT("Kapre") })
		{
			Out.Add({ Name, TEXT("Malapit na · Coming soon"), false, EPlayMode::Menu, true });
		}
		return Out;
	}

	// the logo image is 1672 x 941
	static constexpr float LOGO_ASPECT = 1672.0f / 941.0f;
	static constexpr float BUTTON_W = 600.0f, BUTTON_H = 62.0f, BUTTON_Y = 452.0f, BUTTON_STEP = 76.0f;
	static constexpr float CARD_W = 230.0f, CARD_H = 92.0f, CARD_GAP = 24.0f, CARD_Y = 700.0f;

	FBox2D LogoRect(float DesignW)
	{
		const float Lw = FMath::Min(DesignW * 0.46f, 740.0f);
		const float X = (DesignW - Lw) * 0.5f;
		return FBox2D(FVector2D(X, 18.0f), FVector2D(X + Lw, 18.0f + Lw / LOGO_ASPECT));
	}

	FBox2D Rect(int32 Index, float DesignW)
	{
		if (Index < 2)
		{
			const float X = (DesignW - BUTTON_W) * 0.5f;
			const float Y = BUTTON_Y + Index * BUTTON_STEP;
			return FBox2D(FVector2D(X, Y), FVector2D(X + BUTTON_W, Y + BUTTON_H));
		}
		const float Row = 3.0f * CARD_W + 2.0f * CARD_GAP;
		const float X = (DesignW - Row) * 0.5f + (Index - 2) * (CARD_W + CARD_GAP);
		return FBox2D(FVector2D(X, CARD_Y), FVector2D(X + CARD_W, CARD_Y + CARD_H));
	}

	int32 Hit(const FVector2D& P, float DesignW)
	{
		for (int32 I = 0; I < 5; ++I)
		{
			if (Rect(I, DesignW).IsInsideOrOn(P))
			{
				return I;
			}
		}
		return -1;
	}
}
