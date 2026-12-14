#include "BakunawaHUD.h"
#include "BakunawaGame.h"
#include "Tune.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "EngineUtils.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"
#include "Camera/PlayerCameraManager.h"
#include "UObject/ConstructorHelpers.h"

// The spike's HUD was laid out for a 1600 x 900 window (stretch: canvas_items, aspect: expand).
static constexpr float DESIGN_H = Menu::DESIGN_H;
// Godot font_size is the em height in pixels; Slate sizes are points (96 dpi): px = pt * 4/3.
static constexpr float PX_TO_PT = 0.75f;

ABakunawaHUD::ABakunawaHUD()
{
	static ConstructorHelpers::FObjectFinder<UFont> F(TEXT("/Engine/EngineFonts/Roboto.Roboto"));
	Font = F.Object;
}

void ABakunawaHUD::Judge(const FString& S, const FLinearColor& Col) { JudgeT = { S, Col, 0.6f }; }
void ABakunawaHUD::Banner(const FString& S, const FLinearColor& Col, float Dur) { BannerT = { S, Col, Dur }; }
void ABakunawaHUD::Pop(const FString& S, const FLinearColor& Col) { PopT = { S, Col, 1.4f }; }

void ABakunawaHUD::Sabay(int32 Count, bool bWithYou)
{
	FLinearColor C = Count >= 4 ? FLinearColor(1.0f, 0.85f, 0.3f) : FLinearColor(0.95f, 0.95f, 0.8f);
	if (!bWithYou)
	{
		C = C * 0.65f;   // Godot darkened(0.35)
		C.A = 1.0f;
	}
	SabayT = { FString::Printf(TEXT("SABAY ×%d!"), Count), C, 0.9f };
	SabayScale = Count >= 4 ? 1.25f : 1.0f;
	SabaySub = Count >= 4 ? TEXT("Ibalik ang buwan!") : TEXT("");
}

void ABakunawaHUD::ShowEnd(const FString& Title, const FString& Body)
{
	EndTitle = Title;
	EndBody = Body;
	bEnded = true;
}

// ------------------------------------------------------------------ drawing helpers (design units)

void ABakunawaHUD::Text(const FString& S, float X, float Y, float W, float Size, const FLinearColor& Col, EAlign Align, float Alpha)
{
	if (S.IsEmpty() || Alpha <= 0.0f || !Font)
	{
		return;
	}
	FSlateFontInfo FontInfo(Font, FMath::Max(1, FMath::RoundToInt(Size * PX_TO_PT * Ui)));
	FontInfo.OutlineSettings.OutlineSize = FMath::Max(1, FMath::RoundToInt(FMath::Max(4.0f, Size / 6.0f) * 0.5f * Ui));
	FontInfo.OutlineSettings.OutlineColor = FLinearColor(0, 0, 0, 0.85f * Alpha);
	TArray<FString> Lines;
	S.ParseIntoArray(Lines, TEXT("\n"), false);
	const float LineH = Size * 1.3f * Ui;
	TSharedPtr<FSlateFontMeasure> Measure;
	if (Align != EAlign::Left && FSlateApplication::IsInitialized())
	{
		Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
	}
	FLinearColor C = Col;
	C.A *= Alpha;
	for (int32 I = 0; I < Lines.Num(); ++I)
	{
		float Px = X * Ui;
		if (Measure.IsValid())
		{
			const float Tw = Measure->Measure(Lines[I], FontInfo).X;
			Px = Align == EAlign::Center ? (X + W * 0.5f) * Ui - Tw * 0.5f : (X + W) * Ui - Tw;
		}
		FCanvasTextItem Item(FVector2D(Px, Y * Ui + I * LineH), FText::FromString(Lines[I]), FontInfo, C);
		Item.BlendMode = SE_BLEND_Translucent;
		Canvas->DrawItem(Item);
	}
}

void ABakunawaHUD::Rect(float X, float Y, float W, float H, const FLinearColor& Col)
{
	FCanvasTileItem Tile(FVector2D(X * Ui, Y * Ui), FVector2D(W * Ui, H * Ui), Col);
	Tile.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Tile);
}

void ABakunawaHUD::Frame(float X, float Y, float W, float H, const FLinearColor& Col, float Thick)
{
	Rect(X, Y, W, Thick, Col);
	Rect(X, Y + H - Thick, W, Thick, Col);
	Rect(X, Y + Thick, Thick, H - 2 * Thick, Col);
	Rect(X + W - Thick, Y + Thick, Thick, H - 2 * Thick, Col);
}

void ABakunawaHUD::Ring(const FVector2D& C, float R, const FLinearColor& Col, float Thick)
{
	constexpr int32 Seg = 48;
	for (int32 I = 0; I < Seg; ++I)
	{
		const float A0 = UE_TWO_PI * I / Seg, A1 = UE_TWO_PI * (I + 1) / Seg;
		const FVector2D P0 = (C + FVector2D(FMath::Cos(A0), FMath::Sin(A0)) * R) * Ui;
		const FVector2D P1 = (C + FVector2D(FMath::Cos(A1), FMath::Sin(A1)) * R) * Ui;
		FCanvasLineItem L(P0, P1);
		L.SetColor(Col);
		L.LineThickness = Thick * Ui;
		L.BlendMode = SE_BLEND_Translucent;
		Canvas->DrawItem(L);
	}
}

void ABakunawaHUD::Disc(const FVector2D& C, float R, const FLinearColor& Col)
{
	FCanvasNGonItem N(C * Ui, FVector2D(R * Ui), 48, Col);
	N.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(N);
}

// ------------------------------------------------------------------ frame

void ABakunawaHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas)
	{
		return;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	const float Dt = LastDraw < 0.0 ? 0.0f : float(Now - LastDraw);
	LastDraw = Now;
	Ui = Canvas->ClipY / DESIGN_H;
	const float W = Canvas->ClipX / Ui;   // design width (aspect: expand)
	const float H = DESIGN_H;
	DesignW = W;
	if (bMenu)
	{
		DrawMenu(W, H);
		return;
	}

	BeatFlash = MoveToward(BeatFlash, 0.0f, Dt * 4.0f);
	JudgeT.T = FMath::Max(0.0f, JudgeT.T - Dt);
	SabayT.T = FMath::Max(0.0f, SabayT.T - Dt);
	BannerT.T = FMath::Max(0.0f, BannerT.T - Dt);
	PopT.T = FMath::Max(0.0f, PopT.T - Dt);

	DrawLabels();

	// moon bar
	const float Bw = 360.0f;
	Rect(24, 38, Bw, 18, FLinearColor(0, 0, 0, 0.55f));
	Rect(24, 38, Bw * (1.0f - Eaten), 18, FMath::Lerp(FLinearColor(1.0f, 0.95f, 0.78f), FLinearColor(0.85f, 0.12f, 0.08f), Eaten));
	Frame(24, 38, Bw, 18, FLinearColor(1, 1, 1, 0.7f), 2);
	// ibalik bar
	Rect(24, 88, Bw, 14, FLinearColor(0, 0, 0, 0.55f));
	float Glow = 1.0f;
	if (CallMeter >= 1.0f)
	{
		Glow = 0.75f + 0.25f * FMath::Sin(FPlatformTime::Seconds() * 12.0);
	}
	Rect(24, 88, Bw * FMath::Clamp(CallMeter, 0.0f, 1.0f), 14, FLinearColor(1.0f * Glow, 0.78f * Glow, 0.25f * Glow, Glow));
	Frame(24, 88, Bw, 14, FLinearColor(1, 0.9f, 0.6f, 0.7f), 2);

	Text(FString::Printf(TEXT("MOON  %d%%   (all eaten = you lose)"), FMath::RoundToInt((1.0f - Eaten) * 100.0f)), 24, 12, 600, 18, FLinearColor::White, EAlign::Left);
	Text(FString::Printf(TEXT("IBALIK  %d%%   (full = THE CALL)"), FMath::FloorToInt(CallMeter * 100.0f)), 24, 62, 600, 18, FLinearColor::White, EAlign::Left);
	Text(Info, 24, 112, W * 0.5f, 20, FLinearColor::White, EAlign::Left);
	Text(Corner, W * 0.5f - 24, 18, W * 0.5f, 16, FLinearColor::White, EAlign::Right);

	if (bEnded)
	{
		Rect(0, 0, W, H, FLinearColor(0, 0, 0, 0.55f));
		Text(EndTitle, 0, H * 0.3f, W, 56, FLinearColor::White, EAlign::Center);
		Text(EndBody, 0, H * 0.3f + 100, W, 26, FLinearColor::White, EAlign::Center);
		return;
	}

	// judge left of the beat ring, SABAY right of it: the centre stays clear for your kid
	Text(JudgeT.Text, 0, H - 142, W * 0.5f - 120, 30, JudgeT.Color, EAlign::Right, FMath::Clamp(JudgeT.T / 0.3f, 0.0f, 1.0f));
	const float Sa = FMath::Clamp(SabayT.T / 0.35f, 0.0f, 1.0f);
	Text(SabayT.Text, W * 0.5f + 120, H - 175, W * 0.5f - 120, 50 * SabayScale, SabayT.Color, EAlign::Left, Sa);
	Text(SabaySub, W * 0.5f + 124, H - 112, W * 0.5f - 124, 24, FLinearColor(1.0f, 0.8f, 0.4f), EAlign::Left, Sa);
	Text(BannerT.Text, 0, 150, W, 28, BannerT.Color, EAlign::Center, FMath::Clamp(BannerT.T / 0.6f, 0.0f, 1.0f));
	Text(PopT.Text, 0, 196, W, 34, PopT.Color, EAlign::Center, FMath::Clamp(PopT.T / 0.4f, 0.0f, 1.0f));
	Text(Prompt, 0, H - 40, W, 22, FLinearColor::White, EAlign::Center);

	// beat ring
	const FVector2D C(W * 0.5f, H - 120);
	const float TargetR = 34.0f;
	if (BeatFlash > 0.0f)
	{
		const FLinearColor Fc = bAccent ? FLinearColor(1.0f, 0.85f, 0.4f, 0.55f * BeatFlash) : FLinearColor(1, 1, 1, 0.4f * BeatFlash);
		Disc(C, TargetR + 6.0f * BeatFlash, Fc);
	}
	Ring(C, TargetR, FLinearColor(1, 1, 1, 0.9f), 4);
	Ring(C, FMath::Lerp(72.0f, TargetR, BeatProgress), FLinearColor(1.0f, 0.85f, 0.4f, 0.35f + 0.6f * BeatProgress), 3);

	// THE CALL
	if (bCallActive)
	{
		static const TCHAR* Words[4] = { TEXT("I-BA-"), TEXT("LIK"), TEXT("ANG BU-"), TEXT("WAN!") };
		const float BoxW = 180.0f, Gap = 16.0f;
		const float X0 = W * 0.5f - (BoxW * 4.0f + Gap * 3.0f) * 0.5f;
		const float Y0 = 200.0f;
		for (int32 I = 0; I < 4; ++I)
		{
			const float Bx = X0 + I * (BoxW + Gap);
			FLinearColor Fill(0.08f, 0.06f, 0.04f, 0.8f);
			if (CallMarks[I] == 1) Fill = FLinearColor(1.0f, 0.78f, 0.25f, 0.95f);
			else if (CallMarks[I] == -1) Fill = FLinearColor(0.35f, 0.3f, 0.3f, 0.9f);
			Rect(Bx, Y0, BoxW, 58, Fill);
			const bool bNow = I == CallIndex;
			Frame(Bx, Y0, BoxW, 58, bNow ? FLinearColor(1, 0.9f, 0.6f) : FLinearColor(1, 1, 1, 0.35f), bNow ? 4.0f : 2.0f);
			const FLinearColor Tc = CallMarks[I] == 1 ? FLinearColor(0.1f, 0.06f, 0.02f) : FLinearColor(1, 0.95f, 0.85f);
			Text(Words[I], Bx, Y0 + 12, BoxW, 30, Tc, EAlign::Center);
		}
	}
}

void ABakunawaHUD::DrawLabels()
{
	ABakunawaGame* Game = nullptr;
	for (TActorIterator<ABakunawaGame> It(GetWorld()); It; ++It)
	{
		Game = *It;
		break;
	}
	if (!Game || !PlayerOwner || !PlayerOwner->PlayerCameraManager)
	{
		return;
	}
	const FVector CamLoc = PlayerOwner->PlayerCameraManager->GetCameraLocation();
	const FVector Fwd = PlayerOwner->PlayerCameraManager->GetCameraRotation().Vector();
	const float HalfFov = FMath::DegreesToRadians(PlayerOwner->PlayerCameraManager->GetFOVAngle() * 0.5f);
	const float ProjScale = (Canvas->ClipX * 0.5f) / FMath::Tan(HalfFov);   // screen px per (cm / cm-depth)
	for (const FWorldLabel& L : Game->Labels)
	{
		if (!L.bVisible || L.Text.IsEmpty())
		{
			continue;
		}
		const FVector U = L.Follow ? L.Follow->GetComponentLocation() + G2U(L.PosG) : G2U(L.PosG);
		const double Depth = FVector::DotProduct(U - CamLoc, Fwd);
		if (Depth < 50.0)
		{
			continue;
		}
		const FVector S = Project(U, false);
		const float EmPx = float(L.Size * ProjScale / Depth);   // Size cm tall in the world
		if (EmPx < 7.0f)
		{
			continue;
		}
		const float Px = FMath::Min(EmPx, 96.0f);
		// Text() works in design units: convert the screen point back
		Text(L.Text, S.X / Ui - 300.0f, S.Y / Ui - Px / Ui * 0.6f, 600.0f, Px / Ui, L.Color, EAlign::Center);
	}
}

int32 ABakunawaHUD::MenuHit(const FVector2D& ScreenPx) const
{
	return Ui > 0.0f ? Menu::Hit(ScreenPx / Ui, DesignW) : -1;
}

void ABakunawaHUD::Padlock(float X, float Y, const FLinearColor& Col)
{
	Ring(FVector2D(X + 9.0f, Y + 2.0f), 6.5f, Col, 3.0f);
	Rect(X, Y + 2.0f, 18.0f, 14.0f, Col);
}

void ABakunawaHUD::DrawMenu(float W, float H)
{
	if (!Logo)
	{
		Logo = LoadObject<UTexture2D>(nullptr, TEXT("/Game/Bakunawa/UI/T_Logo.T_Logo"));
	}
	// darken the sky behind the logo a little, and the ground behind the buttons more
	Rect(0, 0, W, H, FLinearColor(0.0f, 0.01f, 0.03f, 0.18f));
	Rect(0, 440, W, H - 440, FLinearColor(0.0f, 0.01f, 0.03f, 0.22f));
	if (Logo && Logo->GetResource())
	{
		const FBox2D L = Menu::LogoRect(W);
		FCanvasTileItem Tile(L.Min * Ui, Logo->GetResource(), L.GetSize() * Ui, FLinearColor::White);
		Tile.BlendMode = SE_BLEND_Translucent;
		Canvas->DrawItem(Tile);
	}
	int32 Hover = -1;
	if (PlayerOwner)
	{
		float Mx = 0.0f, My = 0.0f;
		if (PlayerOwner->GetMousePosition(Mx, My))
		{
			Hover = MenuHit(FVector2D(Mx, My));
		}
	}
	const FLinearColor Gold(1.0f, 0.82f, 0.42f);
	for (int32 I = 0; I < MenuItems.Num() && I < 5; ++I)
	{
		const Menu::FItem& It = MenuItems[I];
		const FBox2D R = Menu::Rect(I, W);
		const FVector2D S = R.GetSize();
		if (!It.bCard)
		{
			const bool bHot = It.bEnabled && Hover == I;
			Rect(R.Min.X, R.Min.Y, S.X, S.Y, bHot ? FLinearColor(0.96f, 0.74f, 0.28f, 0.95f)
				: It.bEnabled ? FLinearColor(0.03f, 0.06f, 0.10f, 0.78f) : FLinearColor(0.03f, 0.04f, 0.06f, 0.6f));
			Frame(R.Min.X, R.Min.Y, S.X, S.Y, It.bEnabled ? Gold : FLinearColor(0.6f, 0.6f, 0.6f, 0.45f), 2.0f);
			const FLinearColor Ink = bHot ? FLinearColor(0.10f, 0.06f, 0.02f) : It.bEnabled ? FLinearColor::White : FLinearColor(0.62f, 0.62f, 0.66f);
			Text(It.Title, R.Min.X, R.Min.Y + 6.0f, S.X, 25, Ink, EAlign::Center);
			Text(It.Sub, R.Min.X, R.Min.Y + 38.0f, S.X, 14, bHot ? Ink : FLinearColor(0.85f, 0.8f, 0.7f, It.bEnabled ? 0.9f : 0.7f), EAlign::Center);
			Text(FString::Printf(TEXT("%d"), I + 1), R.Max.X - 44.0f, R.Min.Y + 17.0f, 30.0f, 19, It.bEnabled ? (bHot ? Ink : Gold) : FLinearColor(0.5f, 0.5f, 0.5f, 0.6f), EAlign::Center);
			if (!It.bEnabled)
			{
				Padlock(R.Min.X + 22.0f, R.Min.Y + 21.0f, FLinearColor(0.7f, 0.7f, 0.72f, 0.8f));
			}
		}
		else
		{
			Rect(R.Min.X, R.Min.Y, S.X, S.Y, FLinearColor(0.02f, 0.03f, 0.05f, 0.62f));
			Frame(R.Min.X, R.Min.Y, S.X, S.Y, FLinearColor(0.55f, 0.6f, 0.7f, 0.35f), 1.5f);
			Text(It.Title, R.Min.X, R.Min.Y + 22.0f, S.X, 22, FLinearColor(0.78f, 0.8f, 0.86f, 0.85f), EAlign::Center);
			Text(It.Sub, R.Min.X, R.Min.Y + 56.0f, S.X, 14, FLinearColor(0.7f, 0.72f, 0.78f, 0.7f), EAlign::Center);
		}
	}
	Text(TEXT("I-click o pindutin ang 1 / 2   ·   Click or press 1 / 2   ·   Enter = Kabanata 0"), 0, H - 46.0f, W, 14, FLinearColor(0.85f, 0.85f, 0.9f, 0.7f), EAlign::Center);
}
