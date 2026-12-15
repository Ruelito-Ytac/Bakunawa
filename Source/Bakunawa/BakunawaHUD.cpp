#include "BakunawaHUD.h"
#include "BakunawaGame.h"
#include "Tune.h"
#include "Rhythm.h"
#include "Dialogue.h"
#include "Story.h"
#include "UiKit.h"
#include "HudLogic.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "Kid.h"
#include "RenderUtils.h"
#include "EngineUtils.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"
#include "Camera/PlayerCameraManager.h"
#include "UObject/ConstructorHelpers.h"

// The spike's HUD was laid out for a 1600 x 900 window (stretch: canvas_items, aspect: expand).
static constexpr float DESIGN_H = Menu::DESIGN_H;
// the rhythm lane's bar, bottom centre (Dialogue.h, so the corner lines' layout tests know where it is)
static constexpr float LANE_W = Dialogue::LANE_W, LANE_H = Dialogue::LANE_H;
// Godot font_size is the em height in pixels; Slate sizes are points (96 dpi): px = pt * 4/3.
static constexpr float PX_TO_PT = 0.75f;

namespace
{
	// the storybook colours: the story pages, the world tags and the rhythm lane
	const FLinearColor CREAM(0.96f, 0.91f, 0.80f), BROWN(0.30f, 0.18f, 0.10f), INK(0.20f, 0.12f, 0.06f),
		INK_EN(0.40f, 0.28f, 0.18f), RIBBON(0.55f, 0.10f, 0.08f), NIGHT(0.015f, 0.015f, 0.025f);
	FLinearColor WithA(FLinearColor C, float A)
	{
		C.A *= A;
		return C;
	}
}


ABakunawaHUD::ABakunawaHUD()
{
	static ConstructorHelpers::FObjectFinder<UFont> F(TEXT("/Engine/EngineFonts/Roboto.Roboto"));
	Font = F.Object;
	static ConstructorHelpers::FObjectFinder<UFont> Title(TEXT("/Game/Bakunawa/UI/Fonts/F_Title.F_Title"));
	static ConstructorHelpers::FObjectFinder<UFont> Body(TEXT("/Game/Bakunawa/UI/Fonts/F_Body.F_Body"));
	static ConstructorHelpers::FObjectFinder<UFont> Italic(TEXT("/Game/Bakunawa/UI/Fonts/F_Italic.F_Italic"));
	FontTitle = Title.Object;
	FontBody = Body.Object;
	FontItalic = Italic.Object;
}

UFont* ABakunawaHUD::FontFor(EFace Face) const
{
	UFont* F = Face == EFace::Title ? FontTitle.Get() : Face == EFace::Italic ? FontItalic.Get() : FontBody.Get();
	return F ? F : Font.Get();
}

void ABakunawaHUD::Judge(const FString& S, const FLinearColor& Col) { JudgeT = { S, Col, 0.6f }; }
void ABakunawaHUD::Banner(const FString& S, const FLinearColor& Col, float Dur) { BannerT = { S, Col, Dur }; }
void ABakunawaHUD::Pop(const FString& S, const FLinearColor& Col) { PopT = { S, Col, 1.4f }; }

void ABakunawaHUD::ShowEnd(const FString& Title, const FString& Body)
{
	EndTitle = Title;
	EndBody = Body;
	bEnded = true;
}

// ------------------------------------------------------------------ drawing helpers (design units)

void ABakunawaHUD::Text(const FString& S, float X, float Y, float W, float Size, const FLinearColor& Col, EAlign Align, float Alpha, bool bOutline, EFace Face)
{
	UFont* const F = FontFor(Face);
	if (S.IsEmpty() || Alpha <= 0.0f || !F)
	{
		return;
	}
	FSlateFontInfo FontInfo(F, FMath::Max(1, FMath::RoundToInt(Size * PX_TO_PT * Ui)));
	FontInfo.OutlineSettings.OutlineSize = bOutline ? FMath::Max(1, FMath::RoundToInt(FMath::Max(4.0f, Size / 6.0f) * 0.5f * Ui)) : 0;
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

void ABakunawaHUD::Pill(float X, float Y, float W, float H, const FLinearColor& Col)
{
	// one fan of triangles round the outline: a translucent pill drawn as a rect and two discs went darker where
	// they overlapped
	const float R = H * 0.5f;
	const FVector2D L(X + R, Y + R), Rc(X + FMath::Max(W - R, R), Y + R), Mid = (L + Rc) * 0.5f;
	constexpr int32 HALF = 16;
	TArray<FVector2D> Pts;
	for (int32 I = 0; I <= HALF; ++I)
	{
		const float A = UE_HALF_PI + UE_PI * I / HALF;   // the left end, top to bottom
		Pts.Add(L + FVector2D(FMath::Cos(A), -FMath::Sin(A)) * R);
	}
	for (int32 I = 0; I <= HALF; ++I)
	{
		const float A = -UE_HALF_PI + UE_PI * I / HALF;   // the right end, bottom to top
		Pts.Add(Rc + FVector2D(FMath::Cos(A), -FMath::Sin(A)) * R);
	}
	TArray<FCanvasUVTri> Tris;
	for (int32 I = 0; I < Pts.Num(); ++I)
	{
		FCanvasUVTri T;
		T.V0_Pos = Mid * Ui;
		T.V1_Pos = Pts[I] * Ui;
		T.V2_Pos = Pts[(I + 1) % Pts.Num()] * Ui;
		T.V0_Color = T.V1_Color = T.V2_Color = Col;
		Tris.Add(T);
	}
	FCanvasTriangleItem Item(Tris, GWhiteTexture);
	Item.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Item);
}

float ABakunawaHUD::TextW(const FString& S, float Size, EFace Face) const
{
	UFont* const F = FontFor(Face);
	if (F && FSlateApplication::IsInitialized() && Ui > 0.0f)
	{
		const FSlateFontInfo FontInfo(F, FMath::Max(1, FMath::RoundToInt(Size * PX_TO_PT * Ui)));
		return float(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(S, FontInfo).X) / Ui;
	}
	return Dialogue::RoughWidth(S, Size);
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
	// under a story page the judge word and the pop run out; the banner waits (the Rise banner shows after its page)
	Dialogue::CountDownTimers(JudgeT.T, BannerT.T, PopT.T, Dt, Shown.bPage);
	if (Shown.bPage)
	{
		// a story page covers everything
		DrawPage(W, H);
		return;
	}

	DrawLabels();

	if (!bStory)
	{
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
	}
	Text(Corner, W * 0.5f - 24, 18, W * 0.5f, 16, FLinearColor::White, EAlign::Right);

	if (bEnded)
	{
		Rect(0, 0, W, H, FLinearColor(0, 0, 0, 0.55f));
		Text(EndTitle, 0, H * 0.3f, W, 56, FLinearColor::White, EAlign::Center);
		Text(EndBody, 0, H * 0.3f + 100, W, 26, FLinearColor::White, EAlign::Center);
		DrawStory(W, H, Dt);
		return;
	}

	// the judge word left of the rhythm lane: the centre stays clear for your kid
	Text(JudgeT.Text, 0, H - 138, W * 0.5f - LANE_W * 0.5f - 16.0f, 30, JudgeT.Color, EAlign::Right, FMath::Clamp(JudgeT.T / 0.3f, 0.0f, 1.0f));
	Text(BannerT.Text, 0, 150, W, 28, BannerT.Color, EAlign::Center, FMath::Clamp(BannerT.T / 0.6f, 0.0f, 1.0f));
	Text(PopT.Text, 0, 196, W, 34, PopT.Color, EAlign::Center, FMath::Clamp(PopT.T / 0.4f, 0.0f, 1.0f));
	Text(Prompt, 0, H - 40, W, 22, FLinearColor::White, EAlign::Center);

	DrawLane(W, H, Dt);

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
	DrawStory(W, H, Dt);
}

FString ABakunawaHUD::MarkerText(const FString& Label, float FlatDistM, bool bInReach)
{
	if (bInReach)
	{
		return TEXT("CLICK!");
	}
	int32 M = FMath::RoundToInt(FlatDistM);
	if (FlatDistM >= Tune::PULL_R)
	{
		M = FMath::Max(M, FMath::CeilToInt(Tune::PULL_R));   // out of reach never reads like in reach
	}
	return Label.IsEmpty() ? FString::Printf(TEXT("%d m"), M) : FString::Printf(TEXT("%s  %d m"), *Label, M);
}

void ABakunawaHUD::LaneHit(int32 Beat, float Quality)
{
	LaneHits.Add({ Beat, Quality, LaneClock });
}

void ABakunawaHUD::DrawLane(float W, float H, float Dt)
{
	LaneAlpha = MoveToward(LaneAlpha, bLane ? 1.0f : 0.0f, Dt / 0.2f);
	const double Now = LaneClock;
	LaneHits.RemoveAll([Now](const FLaneHit& L) { return Now - L.At > 2.0; });
	if (LaneAlpha <= 0.0f)
	{
		return;
	}
	const float A = LaneAlpha;
	const float X0 = W * 0.5f - LANE_W * 0.5f, Yc = H - Dialogue::LANE_UP;
	const float HitX = X0 + 46.0f;                 // the hit point, at the left end
	const float EndX = X0 + LANE_W - 150.0f;       // circles enter here; the label sits right of it
	const FLinearColor Gold(1.0f, 0.82f, 0.35f), Grey(0.5f, 0.45f, 0.4f);
	// the storybook lane (2026-12-15 fix list: "improve the UI"): a dark wooden bar with a brown rim and a soft shadow,
	// a cream groove the beads roll along, a drum head at the hit point
	const FLinearColor Wood(0.045f, 0.027f, 0.015f), Rim(0.3f, 0.19f, 0.1f);   // linear: a dark wood, a brown rim
	Pill(X0 + 3.0f, Yc - LANE_H * 0.5f + 5.0f, LANE_W, LANE_H, FLinearColor(0, 0, 0, 0.25f * A));
	Pill(X0 - 3.0f, Yc - LANE_H * 0.5f - 3.0f, LANE_W + 6.0f, LANE_H + 6.0f, WithA(Rim, 0.95f * A));
	Pill(X0, Yc - LANE_H * 0.5f, LANE_W, LANE_H, WithA(Wood, 0.9f * A));
	Rect(HitX, Yc - 2.0f, EndX - HitX, 4.0f, WithA(CREAM, 0.22f * A));
	Disc(FVector2D(HitX, Yc), 24.0f, WithA(BROWN, 0.95f * A));
	Disc(FVector2D(HitX, Yc), 21.0f, WithA(CREAM, 0.9f * A));
	Disc(FVector2D(HitX, Yc), 14.0f, FLinearColor(0.93f, 0.85f, 0.7f, 0.9f * A));

	static const TCHAR* Words[4] = { TEXT("I-BA-"), TEXT("LIK"), TEXT("ANG BU-"), TEXT("WAN!") };
	float Pulse = 0.0f;   // the hit point swells as each circle reaches it
	for (int32 N = FMath::Max(0, LaneBeat.NextN - 2); N <= LaneBeat.NextN + Rhythm::LEAD_BEATS; ++N)
	{
		const float P = Rhythm::LanePos(LaneBeat.BeatTime(N), Now, LaneBeat.Period, LaneShift);
		if (P > 1.0f)
		{
			continue;
		}
		const float Since = -P * float(LaneBeat.Period) * Rhythm::LEAD_BEATS;   // seconds past the hit point
		if (Since >= 0.0f)
		{
			Pulse = FMath::Max(Pulse, 1.0f - Since / 0.25f);
		}
		// a good hit wins over an earlier miss on the same beat (the circle bursts, it does not stay grey)
		const FLaneHit* Hit = LaneHits.FindByPredicate([N](const FLaneHit& L) { return L.Beat == N && L.Quality > 0.0f; });
		if (!Hit)
		{
			Hit = LaneHits.FindByPredicate([N](const FLaneHit& L) { return L.Beat == N; });
		}
		const bool bCall = LaneCallFirst >= 0 && N >= LaneCallFirst && N < LaneCallFirst + 4;
		const bool bBig = bCall || N % 4 == 0;
		const float R = bBig ? 17.0f : 12.0f;
		if (Hit && Hit->Quality > 0.0f)
		{
			// a hit: the circle bursts on the hit point
			const float Age = float(Now - Hit->At);
			if (Age < 0.3f)
			{
				const FLinearColor Bc = Hit->Quality >= 1.0f ? Gold : FLinearColor::White;
				Ring(FVector2D(HitX, Yc), R + 34.0f * Age / 0.3f, Bc * FLinearColor(1, 1, 1, A * (1.0f - Age / 0.3f)), 4);
			}
			continue;
		}
		const float X = HitX + P * (EndX - HitX);
		float Ca = A * FMath::Clamp((1.0f - P) / 0.12f, 0.0f, 1.0f);    // fades in at the right end
		FLinearColor Col = bBig ? Gold : FLinearColor(0.95f, 0.95f, 0.9f);
		if (P < 0.0f || Hit)
		{
			// missed, or gone past unhit: grey, sliding on off the bar's left end
			Col = Grey;
			Ca *= FMath::Clamp(1.0f + (X - HitX) / (HitX - X0), 0.0f, 1.0f);
		}
		if (Ca <= 0.0f)
		{
			continue;
		}
		Disc(FVector2D(X, Yc), R + 2.5f, WithA(BROWN, Ca));
		Disc(FVector2D(X, Yc), R, Col * FLinearColor(1, 1, 1, Ca));
		Disc(FVector2D(X - R * 0.3f, Yc - R * 0.3f), R * 0.3f, FLinearColor(1, 1, 1, 0.45f * Ca));   // a bead's shine
		if (bCall)
		{
			Text(Words[N - LaneCallFirst], X - 60.0f, Yc - LANE_H * 0.5f - 30.0f, 120.0f, 20, Gold, EAlign::Center, Ca);
		}
	}
	Ring(FVector2D(HitX, Yc), 23.0f + 5.0f * Pulse, WithA(Gold, (0.7f + 0.3f * Pulse) * A), 3.5f);
	if (bLane)   // the label goes with the lane at once (a stale "Gising 4/5" stayed while it faded)
	{
		Text(LaneLabel, EndX + 26.0f, Yc - 15.0f, X0 + LANE_W - EndX - 32.0f, 24, CREAM, EAlign::Left, A);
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
	const float Now = float(GetWorld()->GetRealTimeSeconds());
	for (int32 Li = 0; Li < Game->Labels.Num(); ++Li)
	{
		const FWorldLabel& L = Game->Labels[Li];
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
		if (L.Style == ELabelStyle::Plain)
		{
			const float EmPx = float(L.Size * ProjScale / Depth);   // Size cm tall in the world
			if (EmPx < 7.0f)
			{
				continue;
			}
			const float Px = FMath::Min(EmPx, 96.0f);
			// Text() works in design units: convert the screen point back
			Text(L.Text, S.X / Ui - 300.0f, S.Y / Ui - Px / Ui * 0.6f, 600.0f, Px / Ui, L.Color, EAlign::Center);
			continue;
		}
		// storybook tags: a fixed size on screen, a little smaller far away, fading out past their range
		const float Dm = float(Depth) / 100.0f;
		const float Range = L.Style == ELabelStyle::Name ? 26.0f : L.Style == ELabelStyle::Alert ? 200.0f : 60.0f;
		const float A = FMath::Clamp((Range - Dm) / (Range * 0.25f), 0.0f, 1.0f);
		if (A <= 0.0f)
		{
			continue;
		}
		const float K = FMath::Clamp(14.0f / FMath::Max(Dm, 1.0f), 0.62f, 1.0f);
		const FVector2D P(S.X / Ui, S.Y / Ui);   // the anchor, design units
		switch (L.Style)
		{
		case ELabelStyle::Place:
		{
			// a cream tag with a brown rim on a pointer whose tip is the anchor
			const float Ts = 17.0f * K, Th = 30.0f * K, Tw = TextW(L.Text, Ts) + 28.0f * K, Ptr = 9.0f * K;
			const float X = float(P.X) - Tw * 0.5f, Y = float(P.Y) - Ptr - Th;
			Tri(FVector2D(P.X - Ptr - 2.0f, Y + Th - 2.0f), FVector2D(P.X + Ptr + 2.0f, Y + Th - 2.0f), FVector2D(P.X, P.Y + 2.5f), WithA(BROWN, 0.95f * A));
			Pill(X - 2.5f, Y - 2.5f, Tw + 5.0f, Th + 5.0f, WithA(BROWN, 0.95f * A));
			Pill(X, Y, Tw, Th, WithA(CREAM, 0.96f * A));
			Tri(FVector2D(P.X - Ptr, Y + Th - 1.0f), FVector2D(P.X + Ptr, Y + Th - 1.0f), FVector2D(P.X, P.Y), WithA(CREAM, 0.96f * A));
			Text(L.Text, X + 14.0f * K, Y + (Th - Ts * 1.2f) * 0.5f, Tw, Ts, INK, EAlign::Left, A, false);
			break;
		}
		case ELabelStyle::Sleep:
		{
			// a sleepy thought: a night-blue bubble that bobs, two small puffs under it, pips for the bangs so far
			const bool bStir = L.Color.R > L.Color.B;   // HouseLabel: orange once banged on
			const FLinearColor Fill = bStir ? FLinearColor(0.35f, 0.16f, 0.06f, 0.85f) : FLinearColor(0.09f, 0.12f, 0.26f, 0.82f);
			const FLinearColor Ink = bStir ? FLinearColor(1.0f, 0.78f, 0.5f) : FLinearColor(0.82f, 0.9f, 1.0f);
			const float Bob = 3.0f * FMath::Sin(Now * 1.6f + Li * 1.7f);
			const float Ts = 16.0f * K, Th = 26.0f * K, Tw = TextW(L.Text, Ts) + 22.0f * K;
			const float X = float(P.X) - Tw * 0.5f, Y = float(P.Y) - Th - 14.0f * K + Bob;
			Disc(FVector2D(P.X - 3.0f * K, P.Y - 4.0f * K + Bob * 0.4f), 3.0f * K, WithA(Fill, A));
			Disc(FVector2D(P.X - 7.0f * K, P.Y - 10.0f * K + Bob * 0.7f), 4.5f * K, WithA(Fill, A));
			Pill(X, Y, Tw, Th, WithA(Fill, A));
			Text(L.Text, X + 11.0f * K, Y + (Th - Ts * 1.2f) * 0.5f, Tw, Ts, Ink, EAlign::Left, A, false);
			if (L.PipsOf > 0)
			{
				const float Pr = 4.0f * K, Gap = 11.0f * K;
				const float X0 = float(P.X) - (L.PipsOf - 1) * Gap * 0.5f, Yp = Y - 9.0f * K;
				for (int32 I = 0; I < L.PipsOf; ++I)
				{
					const FVector2D C(X0 + I * Gap, Yp);
					Disc(C, Pr + 1.5f, WithA(Fill, A));
					if (I < L.Pips)
					{
						Disc(C, Pr, FLinearColor(1.0f, 0.8f, 0.35f, A));
					}
					else
					{
						Ring(C, Pr - 0.5f, WithA(Ink, 0.7f * A), 1.5f);
					}
				}
			}
			break;
		}
		case ELabelStyle::Name:
		{
			// a small dark pill: the kid's colour as a dot, the name in cream
			const float Ts = 13.0f * K, Th = 20.0f * K, Dot = 4.5f * K;
			const float Tw = TextW(L.Text, Ts) + 26.0f * K;
			const float X = float(P.X) - Tw * 0.5f, Y = float(P.Y) - Th;
			Pill(X, Y, Tw, Th, FLinearColor(0.08f, 0.05f, 0.03f, 0.55f * A));
			Disc(FVector2D(X + 10.0f * K, Y + Th * 0.5f), Dot, FLinearColor(L.Color.R, L.Color.G, L.Color.B, A));
			Text(L.Text, X + 18.0f * K, Y + (Th - Ts * 1.2f) * 0.5f, Tw, Ts, CREAM, EAlign::Left, A, false);
			break;
		}
		case ELabelStyle::Alert:
		default:
		{
			// a red tag that pulses, on a pointer
			const float Pulse = 1.0f + 0.06f * FMath::Sin(Now * 8.0f + Li);
			const float Ts = 17.0f * K * Pulse, Th = 30.0f * K * Pulse, Tw = TextW(L.Text, Ts) + 26.0f * K, Ptr = 8.0f * K;
			const float X = float(P.X) - Tw * 0.5f, Y = float(P.Y) - Ptr - Th;
			const FLinearColor Red(0.72f, 0.14f, 0.09f, 0.94f * A);
			Pill(X - 2.0f, Y - 2.0f, Tw + 4.0f, Th + 4.0f, WithA(CREAM, 0.9f * A));
			Pill(X, Y, Tw, Th, Red);
			Tri(FVector2D(P.X - Ptr, Y + Th - 1.0f), FVector2D(P.X + Ptr, Y + Th - 1.0f), FVector2D(P.X, P.Y), Red);
			Text(L.Text, X + 13.0f * K, Y + (Th - Ts * 1.2f) * 0.5f, Tw, Ts, CREAM, EAlign::Left, A, false);
			break;
		}
		}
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

void ABakunawaHUD::TickStory(float Dt)
{
	CardT = FMath::Max(0.0f, CardT - Dt);
}

void ABakunawaHUD::ShowCard(const FString& Big, const FString& Small, float Dur)
{
	CardBig = Big;
	CardSmall = Small;
	CardT = CardDur = Dur;
}

void ABakunawaHUD::Tri(const FVector2D& A, const FVector2D& B, const FVector2D& C, const FLinearColor& Col)
{
	FCanvasTriangleItem T(A * Ui, B * Ui, C * Ui, GWhiteTexture);
	T.SetColor(Col);
	T.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(T);
}

void ABakunawaHUD::DrawMarker(float W, float H)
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
	const FLinearColor Gold(1.0f, 0.8f, 0.3f, 0.95f);
	const FVector U = G2U(MarkerG + FVector(0.0, 2.4, 0.0));   // over the head of whatever stands there
	const FVector CamLoc = PlayerOwner->PlayerCameraManager->GetCameraLocation();
	const FRotator CamRot = PlayerOwner->PlayerCameraManager->GetCameraRotation();
	const FVector Local = CamRot.UnrotateVector(U - CamLoc);   // X forward, Y right, Z up
	const FString Dist = Game->Player ? MarkerText(MarkerLabel, FlatDist(Game->Player->GPos(), MarkerG), bMarkerReach) : MarkerLabel;
	const float Inset = 70.0f;
	if (Local.X > 50.0)
	{
		const FVector S = Project(U, false);
		const FVector2D P(S.X / Ui, S.Y / Ui);
		if (P.X > Inset && P.X < W - Inset && P.Y > Inset && P.Y < H - Inset)
		{
			const float Bob = 5.0f * FMath::Sin(GetWorld()->GetTimeSeconds() * 3.0f);
			const FVector2D C(P.X, P.Y + Bob);
			const float R = 13.0f;
			Tri(C + FVector2D(0, -R * 1.3f), C + FVector2D(R, 0), C + FVector2D(0, R * 1.3f), Gold);
			Tri(C + FVector2D(0, -R * 1.3f), C + FVector2D(-R, 0), C + FVector2D(0, R * 1.3f), Gold);
			if (bMarkerReach)
			{
				const float Pulse = 0.5f + 0.5f * FMath::Sin(GetWorld()->GetTimeSeconds() * 8.0f);
				Text(Dist, C.X - 150.0f, C.Y + 18.0f, 300.0f, 30.0f + 6.0f * Pulse, Gold, EAlign::Center);
			}
			else
			{
				Text(Dist, C.X - 150.0f, C.Y + 20.0f, 300.0f, 16, FLinearColor(1.0f, 0.92f, 0.7f), EAlign::Center);
			}
			return;
		}
	}
	// off screen or behind: an arrow on the edge, pointing the way to turn
	FVector2D D(Local.Y, -Local.Z);
	if (Local.X < 0.0)
	{
		D.Y = FMath::Abs(D.Y) * 0.2f;   // behind you: point sideways, not up or down
	}
	if (D.Size() < 1e-3)
	{
		D = FVector2D(0, 1);
	}
	D.Normalize();
	const FVector2D Mid(W * 0.5f, H * 0.5f);
	const float T = FMath::Min((W * 0.5f - Inset) / FMath::Max(FMath::Abs(D.X), 1e-3f), (H * 0.5f - Inset) / FMath::Max(FMath::Abs(D.Y), 1e-3f));
	const FVector2D C = Mid + D * T;
	const FVector2D Side(-D.Y, D.X);
	Tri(C + D * 22.0f, C - D * 8.0f + Side * 14.0f, C - D * 8.0f - Side * 14.0f, Gold);
	Text(Dist, C.X - 150.0f - D.X * 40.0f, C.Y - 8.0f - D.Y * 40.0f, 300.0f, 16, FLinearColor(1.0f, 0.92f, 0.7f), EAlign::Center);
}

void ABakunawaHUD::DrawStory(float W, float H, float Dt)
{
	if (bStory && !Objective.IsEmpty())
	{
		const FLinearColor Gold(1.0f, 0.8f, 0.3f);
		Rect(14, 14, FMath::Min(W - 28.0f, 820.0f), 40, FLinearColor(0.02f, 0.03f, 0.05f, 0.5f));
		Tri(FVector2D(34, 24), FVector2D(42, 34), FVector2D(34, 44), Gold);
		Tri(FVector2D(34, 24), FVector2D(26, 34), FVector2D(34, 44), Gold);
		Text(Objective, 54, 22, FMath::Min(W - 80.0f, 790.0f), 19, FLinearColor::White, EAlign::Left);
	}
	if (bStory && bMarker && CardT <= 0.0f)
	{
		DrawMarker(W, H);
	}
	if (CardT > 0.0f)
	{
		const float A = FMath::Clamp((CardDur - CardT) / 0.4f, 0.0f, 1.0f) * FMath::Clamp(CardT / 0.6f, 0.0f, 1.0f);
		Rect(0, 0, W, H, FLinearColor(0.0f, 0.0f, 0.0f, 0.97f * A));
		Text(CardBig, 0, H * 0.34f, W, 84, FLinearColor(1.0f, 0.93f, 0.78f), EAlign::Center, A);
		Rect(W * 0.5f - 110.0f, H * 0.34f + 104.0f, 220.0f, 2.0f, FLinearColor(1.0f, 0.8f, 0.35f, 0.8f * A));
		Text(CardSmall, 0, H * 0.34f + 116.0f, W, 28, FLinearColor(0.85f, 0.85f, 0.9f), EAlign::Center, A);
	}
	if (Shown.bCorner)
	{
		DrawCorner(W, H);
	}
}

// ------------------------------------------------------------------ the storybook dialogue (Dialogue.h)

void ABakunawaHUD::Gradient(float X, float Y, float W, float H, const FLinearColor& C0, const FLinearColor& C1, bool bVertical)
{
	// two vertex-coloured triangles: a smooth ramp (stacked rects left seams where they overlapped)
	const FVector2D P00 = FVector2D(X, Y) * Ui, P10 = FVector2D(X + W, Y) * Ui, P01 = FVector2D(X, Y + H) * Ui, P11 = FVector2D(X + W, Y + H) * Ui;
	const FLinearColor C00 = C0, C10 = bVertical ? C0 : C1, C01 = bVertical ? C1 : C0, C11 = C1;
	TArray<FCanvasUVTri> Tris;
	FCanvasUVTri T0;
	T0.V0_Pos = P00; T0.V0_Color = C00;
	T0.V1_Pos = P10; T0.V1_Color = C10;
	T0.V2_Pos = P11; T0.V2_Color = C11;
	FCanvasUVTri T1;
	T1.V0_Pos = P00; T1.V0_Color = C00;
	T1.V1_Pos = P11; T1.V1_Color = C11;
	T1.V2_Pos = P01; T1.V2_Color = C01;
	Tris.Add(T0);
	Tris.Add(T1);
	FCanvasTriangleItem Item(Tris, GWhiteTexture);
	Item.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Item);
}

UTexture2D* ABakunawaHUD::StoryTexture(const FString& Path)
{
	if (Path.IsEmpty())
	{
		return nullptr;
	}
	if (const TObjectPtr<UTexture2D>* Found = StoryTex.Find(Path))
	{
		return *Found;
	}
	UTexture2D* Tex = LoadObject<UTexture2D>(nullptr, *Path);
	StoryTex.Add(Path, Tex);
	return Tex;
}

void ABakunawaHUD::Picture(UTexture2D* Tex, const FBox2D& Dest, const FVector2D& UV0, const FVector2D& UV1, float Alpha)
{
	if (!Tex || !Tex->GetResource() || Alpha <= 0.0f)
	{
		return;
	}
	FCanvasTileItem Tile(Dest.Min * Ui, Tex->GetResource(), Dest.GetSize() * Ui, UV0, UV1, FLinearColor(1.0f, 1.0f, 1.0f, Alpha));
	Tile.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Tile);
}

UTexture2D* ABakunawaHUD::KitTex(const TCHAR* Name)
{
	const FName Key(Name);
	if (const TObjectPtr<UTexture2D>* Found = KitTexCache.Find(Key))
	{
		return *Found;
	}
	UTexture2D* Tex = LoadObject<UTexture2D>(nullptr, *UiKit::Path(Name));
	KitTexCache.Add(Key, Tex);
	return Tex;
}

void ABakunawaHUD::Sprite(const TCHAR* Kit, FVector2D Center, FVector2D Size, const FLinearColor& Tint, float RotDeg)
{
	UTexture2D* Tex = KitTex(Kit);
	if (!Tex || !Tex->GetResource() || Tint.A <= 0.0f || Size.X <= 0.0 || Size.Y <= 0.0)
	{
		return;
	}
	FCanvasTileItem Tile((Center - Size * 0.5) * Ui, Tex->GetResource(), Size * Ui, Tint);
	Tile.BlendMode = SE_BLEND_Translucent;
	if (RotDeg != 0.0f)
	{
		Tile.Rotation = FRotator(0.0f, RotDeg, 0.0f);
		Tile.PivotPoint = FVector2D(0.5, 0.5);
	}
	Canvas->DrawItem(Tile);
}

void ABakunawaHUD::Panel(const TCHAR* Kit, const FBox2D& Dest, float MarginPx, float DestMargin, const FLinearColor& Tint)
{
	UTexture2D* Tex = KitTex(Kit);
	if (!Tex || !Tex->GetResource() || Tint.A <= 0.0f)
	{
		return;
	}
	const FVector2D TexSize(Tex->GetSurfaceWidth(), Tex->GetSurfaceHeight());
	for (const UiKit::FSlice& S : UiKit::NineSlice(Dest, TexSize, MarginPx, DestMargin))
	{
		const FVector2D Sz = S.Dest.GetSize();
		if (Sz.X <= 0.0 || Sz.Y <= 0.0)
		{
			continue;
		}
		FCanvasTileItem Tile(S.Dest.Min * Ui, Tex->GetResource(), Sz * Ui, S.UV0, S.UV1, Tint);
		Tile.BlendMode = SE_BLEND_Translucent;
		Canvas->DrawItem(Tile);
	}
}

TArray<FString> ABakunawaHUD::WrapText(const FString& S, float MaxW, float Size, EFace Face) const
{
	UFont* const F = FontFor(Face);
	TSharedPtr<FSlateFontMeasure> Measure;
	if (F && FSlateApplication::IsInitialized())
	{
		Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
	}
	if (!Measure.IsValid() || Ui <= 0.0f)
	{
		return Dialogue::Wrap(S, MaxW, [Size](const FString& X) { return Dialogue::RoughWidth(X, Size); });
	}
	const FSlateFontInfo FontInfo(F, FMath::Max(1, FMath::RoundToInt(Size * PX_TO_PT * Ui)));
	const float Scale = Ui;
	return Dialogue::Wrap(S, MaxW, [&Measure, &FontInfo, Scale](const FString& X) { return float(Measure->Measure(X, FontInfo).X) / Scale; });
}

void ABakunawaHUD::DrawPage(float W, float H)
{
	const FLine& Ln = Shown.Line;
	const float T = Shown.T;
	const float A = FMath::Clamp(T / Dialogue::FADE_IN, 0.0f, 1.0f);
	const float PicA = Shown.bFollows ? 1.0f : A;
	// the picture over a dark screen; on a screen wider than 16:9 its edges fade into dark strips
	Rect(0, 0, W, H, WithA(NIGHT, PicA));
	const Dialogue::FFit Fit = Dialogue::FitPicture(W, H);
	Picture(StoryTexture(Story::PicPath(Ln.Pic)), Fit.Dest, Fit.UV0, Fit.UV1, PicA);
	if (Fit.Dest.Max.Y < H - 0.5)
	{
		// narrower than 4:3: the picture spans the top; its bottom edge fades into the dark below
		constexpr float FadeH = 120.0f;
		const float B = float(Fit.Dest.Max.Y);
		Gradient(0, B - FadeH, W, FadeH, WithA(NIGHT, 0.0f), WithA(NIGHT, PicA), true);
	}
	if (Fit.Dest.Min.X > 0.5)
	{
		constexpr float FadeW = 120.0f;
		const float L = float(Fit.Dest.Min.X), R = float(Fit.Dest.Max.X);
		Gradient(L, 0, FadeW, H, WithA(NIGHT, PicA), WithA(NIGHT, 0.0f), false);
		Gradient(R - FadeW, 0, FadeW, H, WithA(NIGHT, 0.0f), WithA(NIGHT, PicA), false);
	}
	// the words, wrapped to the text column; the box grows to fit them
	const bool bNarrator = Ln.Face == ELolaFace::None;
	const Dialogue::EPageLook Look = Dialogue::PageLook(Ln);
	const float Tw = Dialogue::PageWrapWidth(W, H, Look, Ln.Face);
	const TArray<FString> Tl = WrapText(Ln.Tl, Tw, Dialogue::PAGE_TL);
	const TArray<FString> En = WrapText(Ln.En, Tw, Dialogue::PAGE_EN);
	const Dialogue::FPageLayout L = Dialogue::PageLayout(W, H, Dialogue::LinesHeight(Tl.Num(), Dialogue::PAGE_TL, En.Num(), Dialogue::PAGE_EN), Look, Ln.Face);
	// a soft dark band behind the box keeps the picture from fighting the words
	{
		const float Y0 = float(L.Box.Min.Y) - 140.0f;
		Gradient(0, Y0, W, H - Y0, WithA(NIGHT, 0.0f), WithA(NIGHT, 0.5f * A), true);
	}
	// the header: a card's word and its English, or the legend's title, on a soft dark fade down from the top edge
	const bool bLegend = Story::LegendPage(Ln.Pic) > 0;
	if (bNarrator || bLegend)
	{
		const float Fh = bNarrator ? 300.0f : 100.0f;
		Gradient(0, 0, W, Fh, WithA(NIGHT, (bNarrator ? 0.7f : 0.6f) * A), WithA(NIGHT, 0.0f), true);
	}
	if (bNarrator)
	{
		const EStep S = Story::CardStep(Ln.Pic);
		const TCHAR* Big = Story::CardTl(S);
		const TCHAR* Small = Story::CardEn(S);
		Text(Big ? Big : TEXT(""), 0, 48, W, 72, FLinearColor(1.0f, 0.95f, 0.82f), EAlign::Center, A);
		Rect(W * 0.5f - 110.0f, 150.0f, 220.0f, 2.0f, FLinearColor(1.0f, 0.8f, 0.35f, 0.8f * A));
		Text(Small ? Small : TEXT(""), 0, 162, W, 28, FLinearColor(0.92f, 0.92f, 0.95f), EAlign::Center, A);
	}
	else if (bLegend)
	{
		Text(TEXT("Ang Alamat ng Bakunawa · The Legend of the Bakunawa"), 0, 22, W, 20, FLinearColor(1.0f, 0.93f, 0.8f), EAlign::Center, A);
	}
	const FVector2D B0 = L.Box.Min, Bs = L.Box.GetSize();
	Rect(float(B0.X), float(B0.Y), float(Bs.X), float(Bs.Y), WithA(CREAM, 0.97f * A));
	Frame(float(B0.X), float(B0.Y), float(Bs.X), float(Bs.Y), WithA(BROWN, A), 4.0f);
	if (L.Portrait.bIsValid)
	{
		// Lola, cut off below the knees by the screen's bottom edge, in front of the box's left end
		Picture(StoryTexture(Story::FacePath(Ln.Face)), L.Portrait, FVector2D::ZeroVector, L.PortraitUV1, A);
	}
	if (L.Ribbon.bIsValid)
	{
		const FVector2D R0 = L.Ribbon.Min, Rs = L.Ribbon.GetSize();
		Rect(float(R0.X), float(R0.Y), float(Rs.X), float(Rs.Y), WithA(RIBBON, A));
		Frame(float(R0.X), float(R0.Y), float(Rs.X), float(Rs.Y), WithA(BROWN, A), 2.0f);
		Text(TEXT("LOLA"), float(R0.X), float(R0.Y) + 7.0f, float(Rs.X), 22, CREAM, EAlign::Center, A, false);
	}
	const float Tx = float(L.Text.Min.X), Ty = float(L.Text.Min.Y);
	Text(FString::Join(Tl, TEXT("\n")), Tx, Ty, Tw, Dialogue::PAGE_TL, INK, EAlign::Left, A, false);
	Text(FString::Join(En, TEXT("\n")), Tx, Ty + Tl.Num() * Dialogue::PAGE_TL * Dialogue::LINE_H + 6.0f, Tw, Dialogue::PAGE_EN, INK_EN, EAlign::Left, A, false);
	// the continue arrow, once a press can turn the page
	if (T >= Dialogue::ARROW_AFTER)
	{
		const float Aa = FMath::Clamp((T - Dialogue::ARROW_AFTER) / 0.2f, 0.0f, 1.0f);
		const float Bob = 4.0f * FMath::Sin(T * 4.0f);
		const FVector2D C = L.Arrow.GetCenter() + FVector2D(Bob, 0.0f);
		Tri(C + FVector2D(-9.0f, -13.0f), C + FVector2D(-9.0f, 13.0f), C + FVector2D(13.0f, 0.0f), WithA(RIBBON, Aa));
		const int32 Page = Story::LegendPage(Ln.Pic);
		if (Page > 0)
		{
			Text(FString::Printf(TEXT("%d / %d"), Page, Story::LEGEND_PAGES), float(L.Counter.Min.X), float(L.Counter.Min.Y) + 2.0f,
				float(L.Counter.GetSize().X), 17, INK_EN, EAlign::Center, Aa, false);
		}
	}
}

void ABakunawaHUD::DrawCorner(float W, float H)
{
	const FLine& Ln = Shown.Line;
	const float A = FMath::Clamp(Shown.T / 0.2f, 0.0f, 1.0f) * FMath::Clamp((Ln.Secs - Shown.T) / 0.3f, 0.0f, 1.0f);
	if (A <= 0.0f)
	{
		return;
	}
	const float Tw = float(Dialogue::CornerLayout(W, H, 0.0f).Text.GetSize().X);
	const TArray<FString> Tl = WrapText(Ln.Tl, Tw, Dialogue::CORNER_TL);
	const TArray<FString> En = WrapText(Ln.En, Tw, Dialogue::CORNER_EN);
	const Dialogue::FCornerLayout C = Dialogue::CornerLayout(W, H, Dialogue::LinesHeight(Tl.Num(), Dialogue::CORNER_TL, En.Num(), Dialogue::CORNER_EN));
	const FVector2D B0 = C.Box.Min, Bs = C.Box.GetSize();
	Rect(float(B0.X), float(B0.Y), float(Bs.X), float(Bs.Y), WithA(CREAM, 0.95f * A));
	Frame(float(B0.X), float(B0.Y), float(Bs.X), float(Bs.Y), WithA(BROWN, A), 3.0f);
	if (Ln.Face != ELolaFace::None)
	{
		const FVector2D F0 = C.Face.Min, Fs = C.Face.GetSize();
		Rect(float(F0.X), float(F0.Y), float(Fs.X), float(Fs.Y), WithA(FLinearColor(0.85f, 0.78f, 0.64f), A));
		Picture(StoryTexture(Story::FacePath(Ln.Face)), C.Face, C.FaceUV0, C.FaceUV1, A);
		Frame(float(F0.X), float(F0.Y), float(Fs.X), float(Fs.Y), WithA(BROWN, A), 3.0f);
	}
	const float Tx = float(C.Text.Min.X), Ty = float(C.Text.Min.Y);
	Text(FString::Join(Tl, TEXT("\n")), Tx, Ty, Tw, Dialogue::CORNER_TL, INK, EAlign::Left, A, false);
	Text(FString::Join(En, TEXT("\n")), Tx, Ty + Tl.Num() * Dialogue::CORNER_TL * Dialogue::LINE_H + 6.0f, Tw, Dialogue::CORNER_EN, INK_EN, EAlign::Left, A, false);
}
