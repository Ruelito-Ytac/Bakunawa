#include "BakunawaHUD.h"
#include "BakunawaGame.h"
#include "Tune.h"
#include "Rhythm.h"
#include "Dialogue.h"
#include "Story.h"
#include "UiKit.h"
#include "HudLogic.h"
#include "Glyphs.h"
#include "BakunawaPlayerController.h"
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
	const FLinearColor CREAM(0.96f, 0.91f, 0.80f), BROWN(0.30f, 0.18f, 0.10f), INK(0.045f, 0.028f, 0.014f),
		INK_EN(0.15f, 0.10f, 0.055f), RIBBON(0.55f, 0.10f, 0.08f), NIGHT(0.015f, 0.015f, 0.025f);
	// the UI pass (kit) colours: brass gold text, the brass edge, warm white text, the night panel
	// the mockup's colours (hud-v1.html), as sRGB hex: the Canvas takes linear colours (final review)
	const FLinearColor GOLD = UiKit::Srgb(0xf0c870), BRASS = UiKit::Srgb(0xe3b95a), WARM = UiKit::Srgb(0xf6ecd6),
		PANEL = UiKit::Srgb(0x101222),
		AMBER = UiKit::Srgb(0xffa23c);   // the main task's ember (MainQuest / MainEdge / MainTrack)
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
void ABakunawaHUD::PulseMoon(float Strength) { MoonFlash = FMath::Max(MoonFlash, FMath::Clamp(Strength, 0.0f, 1.0f)); }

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
	if (!bShotUiRead)
	{
		bShotUiRead = true;
		FParse::Value(FCommandLine::Get(), TEXT("-OpenUi="), ShotUi);
	}
	{
		const ABakunawaGame* Gm = GameNow();
		const ABakunawaPlayerController* Pc = Cast<ABakunawaPlayerController>(PlayerOwner);
		Dev = Glyphs::Effective(Gm ? Gm->Prefs.Prompts : EPrompts::Auto, Pc ? Pc->Device : EDevice::KeyboardMouse);
		if (Dev == EDevice::Pad)
		{
			for (FString* S : { &Prompt, &Objective, &BannerT.Text, &PopT.Text, &EndBody, &CardSmall })
			{
				*S = Glyphs::ForDevice(*S, Dev);
			}
		}
	}
	DrawScreen(W, H, Dt);
	if (bSettingsOpen || ShotUi == TEXT("settings"))
	{
		DrawSettings(W, H);
	}
	else if (bPauseOpen || ShotUi == TEXT("pause"))
	{
		DrawPause(W, H);
	}
}

void ABakunawaHUD::DrawScreen(float W, float H, float Dt)
{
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

	// the night: the Bakunawa's HP top centre, the moon under it (the tracker carries the Gising row)
	MoonFlash = FMath::Max(0.0f, MoonFlash - Dt / 0.4f);
	const ABakunawaGame* Game = GameNow();
	if (Game)
	{
		LaneStyle = Game->Prefs.Lane;
	}
	if (Game && (Game->Mode == EPlayMode::Night || Game->Mode == EPlayMode::Match))
	{
		DrawBoss(W, H, Dt);
	}
	// the keys hint, small, top right (Task 10 makes it the menu hint)
	const FBox2D MenuBox = HudLogic::TopLayout(W).Menu;
	{
		// the pause key, top right (Esc opens the pause menu; the timing offset lives in Settings now)
		const FString Lbl = TEXT("Ihinto · Pause");
		const float Ts = 15.0f, Cs = 26.0f, Tw = TextW(Lbl, Ts);
		const float Cy = float(MenuBox.GetCenter().Y);
		const FString PauseKey = Glyphs::Words(EAction::Pause, Dev);
		const float Kx = float(MenuBox.Max.X) - Tw - 8.0f - ChipW(PauseKey, Cs);
		Chip(PauseKey, Kx, Cy, Cs, 0.85f);
		Text(Lbl, float(MenuBox.Max.X) - Tw, Cy - Ts * 0.66f, Tw + 4.0f, Ts, WithA(WARM, 0.8f), EAlign::Left);
	}

	if (bEnded)
	{
		// the night-glass panel with its brass frame: the title in Cinzel, the stats, the keys line dimmer
		Rect(0, 0, W, H, FLinearColor(0, 0, 0, 0.55f));
		TArray<FString> Rows;
		EndBody.ParseIntoArray(Rows, TEXT("\n"), false);
		const float Ts = 46.0f, Bs = 20.0f, Rh = Bs * 1.45f;
		float Pw = TextW(EndTitle, Ts, EFace::Title);
		for (const FString& R : Rows)
		{
			Pw = FMath::Max(Pw, TextW(R, Bs));
		}
		Pw = FMath::Min(Pw + 120.0f, W - 40.0f);
		const float Ph = 56.0f + Ts * 1.3f + 22.0f + Rows.Num() * Rh + 40.0f;
		const float Px = W * 0.5f - Pw * 0.5f, Py = H * 0.46f - Ph * 0.5f;
		Panel(TEXT("PanelGlass"), FBox2D(FVector2D(Px, Py), FVector2D(Px + Pw, Py + Ph)), 96.0f, 30.0f, FLinearColor(0.5f, 0.52f, 0.66f, 0.96f));
		Text(EndTitle, Px, Py + 52.0f, Pw, Ts, GOLD, EAlign::Center, 1.0f, true, EFace::Title);
		Rule(W * 0.5f, Py + 52.0f + Ts * 1.3f + 8.0f, FMath::Min(220.0f, Pw * 0.35f), 1.0f);
		for (int32 I = 0; I < Rows.Num(); ++I)
		{
			const bool bKeys = I == Rows.Num() - 1 && Rows.Num() > 1;
			Text(Rows[I], Px, Py + 52.0f + Ts * 1.3f + 22.0f + I * Rh, Pw, Bs, bKeys ? WithA(WARM, 0.7f) : WARM, EAlign::Center);
		}
		DrawStory(W, H, Dt);
		return;
	}

	DrawBanner(W, H);
	DrawPrompt(W, H);

	DrawLane(W, H, Dt);   // THE CALL plays on the lane: its gold notes carry the syllables
	DrawJudge(W, H);
	DrawStory(W, H, Dt);
}

FString ABakunawaHUD::MarkerText(const FString& Label, float FlatDistM, bool bInReach)
{
	if (bInReach)
	{
		return FString();   // in reach the marker says nothing: the prompt names the key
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
	const float X0 = W * 0.5f - LANE_W * 0.5f, Yc = H - Dialogue::LANE_UP, Top = Yc - LANE_H * 0.5f;
	const float HitX = X0 + 46.0f;                 // the hit point (the gong), at the left end
	const float EndX = X0 + LANE_W - 165.0f;       // notes enter here; the end plaque sits right of it
	// the base: the chosen style's capsule with its brass rim (UI pass), a soft shadow under it, a dark groove where
	// the notes roll so they read on the busy banig and the bright glass
	static const FLinearColor BaseTint[3] = { FLinearColor(0.62f, 0.58f, 0.55f), FLinearColor(0.9f, 0.86f, 0.84f), FLinearColor(0.66f, 0.7f, 0.84f) };
	static const float GrooveA[3] = { 0.8f, 0.5f, 0.45f };   // the banig weave is the busiest: it stays a frame
	const int32 Si = FMath::Clamp(int32(LaneStyle), 0, 2);
	Pill(X0 + 3.0f, Top + 6.0f, LANE_W, LANE_H, FLinearColor(0, 0, 0, 0.3f * A));
	Panel(UiKit::LaneBase(LaneStyle), FBox2D(FVector2D(X0, Top), FVector2D(X0 + LANE_W, Top + LANE_H)), 64.0f, LANE_H * 0.5f, WithA(BaseTint[Si], A));
	Pill(HitX - 6.0f, Yc - 17.0f, EndX - HitX + 26.0f, 34.0f, FLinearColor(0.012f, 0.012f, 0.025f, GrooveA[Si] * A));
	Rect(HitX + 26.0f, Yc - 1.0f, EndX - HitX - 26.0f, 2.0f, WithA(GOLD, 0.28f * A));

	static const TCHAR* Words[4] = { TEXT("I-BA-"), TEXT("LIK"), TEXT("ANG BU-"), TEXT("WAN!") };
	const FLinearColor Grey(0.45f, 0.42f, 0.42f);
	float Pulse = 0.0f;   // the gong swells as each note reaches it
	struct FNote { const TCHAR* Kit; FVector2D C; float S; FLinearColor Tint; int32 CallI; };
	TArray<FNote, TInlineAllocator<16>> Notes;
	TArray<FNote, TInlineAllocator<8>> Bursts;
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
		// a good hit wins over an earlier miss on the same beat (the note bursts, it does not stay grey)
		const FLaneHit* Hit = LaneHits.FindByPredicate([N](const FLaneHit& L) { return L.Beat == N && L.Quality > 0.0f; });
		if (!Hit)
		{
			Hit = LaneHits.FindByPredicate([N](const FLaneHit& L) { return L.Beat == N; });
		}
		const int32 CallI = LaneCallFirst >= 0 && N >= LaneCallFirst && N < LaneCallFirst + 4 ? N - LaneCallFirst : -1;
		const bool bAccent = CallI < 0 && N % 4 == 0;
		const TCHAR* Kit = CallI >= 0 ? TEXT("NoteCall") : bAccent ? TEXT("NoteAccent") : TEXT("NoteCapiz");
		const float R = CallI >= 0 || bAccent ? 17.0f : 12.0f;
		const float S = R / 0.46f;   // the kit's disc is 0.46 of its picture
		if (Hit && Hit->Quality > 0.0f)
		{
			// a hit: the note bursts on the gong, a ring flies out
			const float Age = float(Now - Hit->At);
			if (Age < 0.3f)
			{
				const float K = Age / 0.3f;
				const FLinearColor Bc = Hit->Quality >= 1.0f ? GOLD : WARM;
				Ring(FVector2D(HitX, Yc), R + 34.0f * K, Bc * FLinearColor(1, 1, 1, A * (1.0f - K)), 4.0f);
				Bursts.Add({ Kit, FVector2D(HitX, Yc), S * (1.0f + 0.6f * K), FLinearColor(1, 1, 1, A * (1.0f - K)), -1 });
			}
			continue;
		}
		const float X = HitX + P * (EndX - HitX);
		float Ca = A * FMath::Clamp((1.0f - P) / 0.12f, 0.0f, 1.0f);    // fades in at the right end
		FLinearColor Tint = FLinearColor::White;
		if (P < 0.0f || Hit)
		{
			// missed, or gone past unhit: grey, sliding off the lane's left end
			Tint = Grey;
			Ca *= FMath::Clamp(1.0f + (X - HitX) / (HitX - X0), 0.0f, 1.0f);
		}
		if (CallI >= 0 && CallMarks[CallI] == -1)
		{
			Tint = Grey;   // THE CALL missed this beat
		}
		if (Ca <= 0.0f)
		{
			continue;
		}
		Notes.Add({ Kit, FVector2D(X, Yc), S, Tint * FLinearColor(1, 1, 1, Ca), CallI });
	}
	// the gong (the hit point): a brass ring that swells and brightens as each note reaches it
	Disc(FVector2D(HitX, Yc), 23.0f, FLinearColor(0.012f, 0.012f, 0.025f, 0.8f * A));   // the gong's dark face
	Disc(FVector2D(HitX, Yc), 22.0f, WithA(GOLD, 0.22f * Pulse * A));
	const float Gl = 0.82f + 0.18f * Pulse;
	Sprite(TEXT("Gong"), FVector2D(HitX, Yc), FVector2D(66, 66) * (1.0f + 0.08f * Pulse), FLinearColor(Gl, Gl, Gl, A));
	// the notes, farthest first so the next one is on top
	for (int32 I = Notes.Num() - 1; I >= 0; --I)
	{
		const FNote& Nt = Notes[I];
		Disc(Nt.C + FVector2D(1.5, 2.5), Nt.S * 0.46f, FLinearColor(0, 0, 0, 0.35f * Nt.Tint.A));
		Sprite(Nt.Kit, Nt.C, FVector2D(Nt.S, Nt.S), Nt.Tint);
		if (Nt.CallI >= 0)
		{
			const FLinearColor Wc = CallMarks[Nt.CallI] == -1 ? Grey : GOLD;
			Text(Words[Nt.CallI], float(Nt.C.X) - 70.0f, Top - 27.0f, 140.0f, 18.0f, Wc, EAlign::Center, Nt.Tint.A, true, EFace::Title);
		}
	}
	for (const FNote& B : Bursts)
	{
		Sprite(B.Kit, B.C, FVector2D(B.S, B.S), B.Tint);
	}
	// the end plaque: what you play for, its count in gold ("Gising 2/5")
	if (bLane && !LaneLabel.IsEmpty())   // the label goes with the lane at once (a stale "Gising 4/5" stayed while it faded)
	{
		FString Head = LaneLabel, Count;
		int32 Sp = INDEX_NONE;
		if (LaneLabel.FindLastChar(TCHAR(' '), Sp) && LaneLabel.Mid(Sp + 1).Contains(TEXT("/")))
		{
			Head = LaneLabel.Left(Sp);
			Count = LaneLabel.Mid(Sp + 1);
		}
		const float Ls = 16.0f, Gap = Count.IsEmpty() ? 0.0f : 6.0f;
		const float Hw = TextW(Head, Ls), Cw = Count.IsEmpty() ? 0.0f : TextW(Count, Ls);
		const float Px = EndX + 14.0f;
		const float Pw = FMath::Max(X0 + LANE_W - 4.0f - Px, Hw + Gap + Cw + 80.0f);   // the sun ends take ~28 each
		Panel(TEXT("LanePlaque"), FBox2D(FVector2D(Px, Top), FVector2D(Px + Pw, Top + LANE_H)), 48.0f, 24.0f, FLinearColor(1, 1, 1, A));
		const float Tx = Px + (Pw - (Hw + Gap + Cw)) * 0.5f, Ty = Yc - Ls * 0.68f;
		Text(Head, Tx, Ty, Hw + 8.0f, Ls, WARM, EAlign::Left, A);
		if (!Count.IsEmpty())
		{
			Text(Count, Tx + Hw + Gap, Ty, Cw + 8.0f, Ls, GOLD, EAlign::Left, A);
		}
	}
}

void ABakunawaHUD::DrawJudge(float W, float H)
{
	const FString Word = HudLogic::JudgeWord(JudgeT.Text);
	if (Word.IsEmpty() || JudgeT.T <= 0.0f)
	{
		return;
	}
	const FLinearColor Col = Word == TEXT("PERFECT") ? GOLD : Word == TEXT("GOOD") ? WARM
		: Word == TEXT("MISS") ? FLinearColor(0.78f, 0.45f, 0.42f) : JudgeT.Color;
	const float Fade = FMath::Clamp(JudgeT.T / 0.3f, 0.0f, 1.0f);
	const float Pop = FMath::Clamp((JudgeT.T - 0.45f) / 0.15f, 0.0f, 1.0f);   // a small pop as it lands
	const float S = 24.0f + 5.0f * Pop;
	const float HitX = W * 0.5f - LANE_W * 0.5f + 46.0f, Top = H - Dialogue::LANE_UP - LANE_H * 0.5f;
	Text(Word, HitX - 120.0f, Top - 33.0f - S * 0.6f, 240.0f, S, Col, EAlign::Center, Fade, true, EFace::Title);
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
	const bool bMainOn = MainMarkerOn();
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
		// the main task leads: while its marker is up the other badges draw smaller and dimmer (alerts never)
		const HudLogic::FBadgeLook Look = L.Style == ELabelStyle::Alert ? HudLogic::FBadgeLook()
			: HudLogic::SideBadge(bMainOn, float(FVector::Dist2D(U, G2U(MarkerG))) / 100.0f);
		const float A = Look.Alpha * FMath::Clamp((Range - Dm) / (Range * 0.25f), 0.0f, 1.0f);
		if (A <= 0.0f)
		{
			continue;
		}
		const float K = Look.Scale * FMath::Clamp(14.0f / FMath::Max(Dm, 1.0f), 0.62f, 1.0f);
		const FVector2D P(S.X / Ui, S.Y / Ui);   // the anchor, design units
		if (HudLogic::TagBlocked(P, L.Style == ELabelStyle::Alert, TrackerBox, DesignW))
		{
			continue;   // a far tag would print through the pause hint, the boss bar or the quest tracker
		}
		switch (L.Style)
		{
		case ELabelStyle::Place:
		{
			// a small brass name (the bell gets its icon), only near you and not where the quest marker already is
			if (bMarker && FVector::Dist2D(U, G2U(MarkerG)) < 300.0)
			{
				break;
			}
			const float Near = Game->Player && !L.Follow ? FlatDist(Game->Player->GPos(), L.PosG) : Dm;
			const float Ap = A * FMath::Clamp((15.0f - Near) / 3.0f, 0.0f, 1.0f);   // full to 12 m, gone by 15 m
			if (Ap <= 0.0f)
			{
				break;
			}
			const float Ts = 15.0f * K;
			const bool bBell = L.Text.Contains(TEXT("BELL"));
			const float Iw = bBell ? 24.0f * K : 0.0f, Ig = bBell ? 5.0f * K : 0.0f;
			const float Tw = TextW(L.Text, Ts, EFace::Title);
			const float X = float(P.X) - (Iw + Ig + Tw) * 0.5f, Y = float(P.Y) - Ts * 1.4f;
			if (bBell)
			{
				Sprite(TEXT("IconBell"), FVector2D(X + Iw * 0.5f, Y + Ts * 0.62f), FVector2D(Iw, Iw), FLinearColor(1, 1, 1, Ap));
			}
			Text(L.Text, X + Iw + Ig, Y, Tw + 8.0f, Ts, GOLD, EAlign::Left, Ap, true, EFace::Title);
			break;
		}
		case ELabelStyle::Sleep:
		{
			// the moon badge with "Zz" that bobs; it warms to orange once banged on; pips for the bangs so far
			const bool bStir = L.Color.R > L.Color.B;   // HouseLabel: orange once banged on
			const FLinearColor Fill = bStir ? FLinearColor(0.35f, 0.16f, 0.06f, 0.85f) : FLinearColor(0.09f, 0.12f, 0.26f, 0.82f);
			const FLinearColor Ink = bStir ? FLinearColor(1.0f, 0.78f, 0.5f) : FLinearColor(0.82f, 0.9f, 1.0f);
			const float Bob = 3.0f * FMath::Sin(Now * 1.6f + Li * 1.7f);
			const float Bs = 44.0f * K;
			const FVector2D Bc(P.X, P.Y - Bs * 0.5f - 4.0f * K + Bob);
			Sprite(TEXT("ZzBadge"), Bc, FVector2D(Bs, Bs), bStir ? FLinearColor(1.0f, 0.7f, 0.42f, A) : FLinearColor(1, 1, 1, A));
			const float Zs = 15.0f * K;
			Text(TEXT("Zz"), float(Bc.X) + Bs * 0.17f - 20.0f * K, float(Bc.Y) - Zs * 0.66f, 40.0f * K, Zs, WARM, EAlign::Center, A, true, EFace::Title);
			const float Y = float(Bc.Y) - Bs * 0.5f;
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
			// just the name, warm white on a dark outline, no box
			const float Ts = 16.0f * FMath::Max(K, 0.82f);   // readable at any distance
			Text(L.Text, float(P.X) - 150.0f, float(P.Y) - Ts * 1.3f, 300.0f, Ts, WARM, EAlign::Center, A, true, EFace::Body);
			break;
		}
		case ELabelStyle::Alert:
		default:
		{
			// a red tag that pulses, on a pointer
			const float Pulse = 1.0f + 0.06f * FMath::Sin(Now * 8.0f + Li);
			const float Ts = 17.0f * K * Pulse, Th = 30.0f * K * Pulse, Tw = TextW(L.Text, Ts) + 26.0f * K, Ptr = 8.0f * K;
			const float X = float(P.X) - Tw * 0.5f, Y = float(P.Y) - Ptr - Th;
			// the UI pass: the warning band's deep red with a brass rim, warm text
			const FLinearColor Red(0.36f, 0.05f, 0.06f, 0.92f * A);
			Pill(X - 1.5f, Y - 1.5f, Tw + 3.0f, Th + 3.0f, WithA(BRASS, 0.95f * A));
			Tri(FVector2D(P.X - Ptr - 1.5f, Y + Th), FVector2D(P.X + Ptr + 1.5f, Y + Th), FVector2D(P.X, P.Y + 2.0f), WithA(BRASS, 0.95f * A));
			Pill(X, Y, Tw, Th, Red);
			Tri(FVector2D(P.X - Ptr, Y + Th - 1.0f), FVector2D(P.X + Ptr, Y + Th - 1.0f), FVector2D(P.X, P.Y), Red);
			Text(L.Text, X + 13.0f * K, Y + (Th - Ts * 1.2f) * 0.5f, Tw, Ts, FLinearColor(1.0f, 0.86f, 0.76f), EAlign::Left, A, false);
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
		if (const ABakunawaPlayerController* Pc = Cast<ABakunawaPlayerController>(PlayerOwner))
		{
			Hover = Pc->MenuSel >= 0 ? Pc->MenuSel : Hover;   // picked with the arrows / D-pad
		}
	}
	for (int32 I = 0; I < MenuItems.Num() && I < 5; ++I)
	{
		// the UI pass: the items on night glass with Cinzel titles, the coming-soon cards dimmer with a padlock
		const Menu::FItem& It = MenuItems[I];
		const FBox2D R = Menu::Rect(I, W);
		const FVector2D S = R.GetSize();
		if (!It.bCard)
		{
			const bool bHot = It.bEnabled && Hover == I;
			const FLinearColor Tint = bHot ? FLinearColor(0.7f, 0.68f, 0.66f, 1.0f) : It.bEnabled ? FLinearColor(0.46f, 0.48f, 0.62f, 0.95f) : FLinearColor(0.3f, 0.31f, 0.38f, 0.85f);
			if (bHot)
			{
				Gradient(R.Min.X - 30.0f, R.Min.Y - 8.0f, S.X * 0.5f + 30.0f, S.Y + 16.0f, WithA(GOLD, 0.0f), WithA(GOLD, 0.18f), false);
				Gradient(R.Min.X + S.X * 0.5f, R.Min.Y - 8.0f, S.X * 0.5f + 30.0f, S.Y + 16.0f, WithA(GOLD, 0.18f), WithA(GOLD, 0.0f), false);
			}
			Panel(TEXT("PanelGlass"), R, 96.0f, 18.0f, Tint);
			const FLinearColor Ink = bHot ? FLinearColor::White : It.bEnabled ? WARM : FLinearColor(0.66f, 0.66f, 0.7f);
			Text(It.Title, R.Min.X, R.Min.Y + 7.0f, S.X, 23, bHot ? GOLD : Ink, EAlign::Center, 1.0f, true, EFace::Title);
			Text(It.Sub, R.Min.X, R.Min.Y + 38.0f, S.X, 14, WithA(Ink, It.bEnabled ? 0.85f : 0.7f), EAlign::Center);
			if (Dev != EDevice::Pad)
			{
				Chip(FString::Printf(TEXT("%d"), I + 1), R.Max.X - 52.0f, R.Min.Y + S.Y * 0.5f, 30.0f, It.bEnabled ? 1.0f : 0.45f);   // a pad picks with the D-pad
			}
			if (!It.bEnabled)
			{
				Padlock(R.Min.X + 24.0f, R.Min.Y + 21.0f, FLinearColor(0.75f, 0.75f, 0.78f, 0.85f));
			}
		}
		else
		{
			Panel(TEXT("PanelGlass"), R, 96.0f, 16.0f, FLinearColor(0.28f, 0.3f, 0.38f, 0.8f));
			Text(It.Title, R.Min.X, R.Min.Y + 22.0f, S.X, 20, FLinearColor(0.8f, 0.8f, 0.84f, 0.85f), EAlign::Center, 1.0f, true, EFace::Title);
			Text(It.Sub, R.Min.X, R.Min.Y + 56.0f, S.X, 14, FLinearColor(0.72f, 0.73f, 0.78f, 0.7f), EAlign::Center, 1.0f, true, EFace::Italic);
			Padlock(R.Max.X - 34.0f, R.Min.Y + 12.0f, FLinearColor(0.7f, 0.7f, 0.74f, 0.6f));
		}
	}
	// the gear (Settings), top right
	{
		const FBox2D G = MenuUi::GearRect(W);
		bool bGearHot = false;
		if (PlayerOwner)
		{
			float Mx = 0.0f, My = 0.0f;
			bGearHot = PlayerOwner->GetMousePosition(Mx, My) && G.IsInsideOrOn(ToDesign(FVector2D(Mx, My)));
		}
		if (bGearHot)
		{
			Disc(G.GetCenter(), 34.0f, WithA(GOLD, 0.2f));
		}
		Sprite(TEXT("IconGear"), G.GetCenter(), G.GetSize(), bGearHot ? FLinearColor::White : FLinearColor(0.85f, 0.85f, 0.85f, 1.0f));
		Text(TEXT("Mga Setting"), float(G.Min.X) - 90.0f, float(G.Max.Y) + 2.0f, float(G.GetSize().X) + 180.0f, 13, WithA(WARM, 0.75f), EAlign::Center);
	}
	if (Dev == EDevice::Pad)
	{
		KeyHints({ { TEXT("A"), TEXT("Piliin · Select") }, { TEXT("Y"), TEXT("Mga Setting · Settings") } }, W * 0.5f, H - 46.0f);
	}
	else
	{
		KeyHints({ { TEXT("1"), TEXT("Kabanata 0") }, { TEXT("2"), TEXT("Bantay Buwan") }, { TEXT("S"), TEXT("Mga Setting · Settings") } }, W * 0.5f, H - 46.0f);
	}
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
	const FVector U = G2U(MarkerG + FVector(0.0, 2.4, 0.0));   // over the head of whatever stands there
	const FVector CamLoc = PlayerOwner->PlayerCameraManager->GetCameraLocation();
	const FRotator CamRot = PlayerOwner->PlayerCameraManager->GetCameraRotation();
	const FVector Local = CamRot.UnrotateVector(U - CamLoc);   // X forward, Y right, Z up
	const float Inset = 70.0f;
	if (Local.X > 50.0)
	{
		const FVector S = Project(U, false);
		const FVector2D P(S.X / Ui, S.Y / Ui);
		if (P.X > Inset && P.X < W - Inset && P.Y > Inset && P.Y < H - Inset)
		{
			const float Now = GetWorld()->GetTimeSeconds();
			const float Bob = 4.0f * FMath::Sin(Now * 3.0f);
			const FVector2D C(P.X, P.Y + Bob);
			const float Pulse = 0.5f + 0.5f * FMath::Sin(Now * (bMarkerReach ? 8.0f : 2.5f));
			// the words under the star: the place and how far, on a plate (in reach none: the prompt names the key)
			FString Metres;
			if (!bMarkerReach && Game->Player)
			{
				const float Fd = FlatDist(Game->Player->GPos(), MarkerG);   // standing on it: no "0 m"
				Metres = Fd < 2.0f ? FString() : MarkerText(FString(), Fd, false);
			}
			const bool bWords = !bMarkerReach && !(MarkerLabel.IsEmpty() && Metres.IsEmpty());
			const FVector2D Plate = PlateSize(MarkerLabel, Metres);
			const float WordsY = float(C.Y) + 34.0f + float(Plate.Y) * 0.5f;
			// the light beam: from the target's ground point up to the marker, so the main task's place reads from afar
			// (none in reach: you are there; it stops above the lane and the prompt, like the edge badge)
			const FVector Foot = CamRot.UnrotateVector(G2U(MarkerG) - CamLoc);
			const float BeamFrom = bWords ? WordsY + float(Plate.Y) * 0.5f + 2.0f : float(C.Y) + 30.0f;
			const float FootY = float(Project(G2U(MarkerG), false).Y / Ui);
			float Top = 0.0f, Bottom = 0.0f;
			if (!bMarkerReach && Foot.X > 50.0 && HudLogic::BeamSpan(BeamFrom, FootY, H - (Dialogue::LANE_UP + 80.0f), Top, Bottom))
			{
				const float Len = Bottom - Top;
				Gradient(C.X - 10.0f, Top, 20.0f, Len, WithA(AMBER, 0.0f), WithA(AMBER, 0.24f + 0.08f * Pulse), true);
				Gradient(C.X - 2.0f, Top, 4.0f, Len, WithA(GOLD, 0.15f), WithA(FLinearColor::White, 0.8f), true);
				if (Bottom >= FootY - 1.0f)
				{
					// the ground point itself (not when the beam was stopped above the lane)
					Disc(FVector2D(C.X, Bottom), 7.0f + 3.0f * Pulse, WithA(AMBER, 0.4f));
					Disc(FVector2D(C.X, Bottom), 3.5f, WithA(FLinearColor::White, 0.9f));
				}
			}
			// the amber main-task star on a slowly turning, breathing copy of itself (the halo)
			const float Halo = bMarkerReach ? 104.0f * (1.0f + 0.12f * Pulse) : 92.0f * (1.0f + 0.05f * Pulse);
			Sprite(TEXT("MainQuest"), C, FVector2D(Halo, Halo), FLinearColor(1.0f, 0.8f, 0.45f, (bMarkerReach ? 0.35f : 0.28f) + 0.2f * Pulse), Now * 20.0f);
			const float Star = bMarkerReach ? 66.0f * (1.0f + 0.06f * Pulse) : 60.0f;
			Sprite(TEXT("MainQuest"), C, FVector2D(Star, Star));
			if (bWords)
			{
				PlateWords(MarkerLabel, Metres, FVector2D(C.X, WordsY));
			}
			return;
		}
	}
	// off screen or behind: the edge badge on the screen's edge, its chevron turned the way to go
	const FVector2D D = HudLogic::EdgeDir(Local);
	// the frame's top stays under the boss bar and the tracker's Gising row; its bottom above the lane and the prompt
	const FVector2D C = HudLogic::EdgePoint(D, W, H, Inset, float(HudLogic::TopLayout(W).Gising.Max.Y) + 44.0f, Dialogue::LANE_UP + 80.0f);
	const float Now = GetWorld()->GetTimeSeconds();
	const float Pulse = 0.5f + 0.5f * FMath::Sin(Now * 3.0f);
	const float Deg = FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X));
	// the amber main-task badge, bigger than any other mark, breathing on a soft copy of itself
	Sprite(TEXT("MainEdge"), C, FVector2D(96, 96) * (1.0f + 0.08f * Pulse), FLinearColor(1.0f, 0.8f, 0.45f, 0.22f + 0.18f * Pulse), Deg);
	Sprite(TEXT("MainEdge"), C, FVector2D(74, 74), FLinearColor::White, Deg);
	const FString Metres = Game->Player ? MarkerText(FString(), FlatDist(Game->Player->GPos(), MarkerG), false) : FString();
	// the words sit beside the badge on their plate, toward the middle of the screen, clear of it
	const FVector2D Pw = PlateSize(MarkerLabel, Metres);
	const float Off = 50.0f + float(FMath::Abs(D.X)) * float(Pw.X) * 0.5f + float(FMath::Abs(D.Y)) * float(Pw.Y) * 0.5f;
	PlateWords(MarkerLabel, Metres, FVector2D(C.X - D.X * Off, C.Y - D.Y * Off));
}

FVector2D ABakunawaHUD::PlateSize(const FString& Label, const FString& Metres)
{
	const float Ls = 19.0f;
	const float Lw = TextW(Label, Ls, EFace::Title) + (Metres.IsEmpty() ? 0.0f : TextW(Metres, Ls) + Ls * 0.6f);
	return FVector2D(Lw + 28.0f, Ls * 1.3f + 12.0f);
}

void ABakunawaHUD::PlateWords(const FString& Label, const FString& Metres, FVector2D Center)
{
	// the main marker's words: the place in Cinzel, the metres in gold, on the night plate with a brass rim
	if (Label.IsEmpty() && Metres.IsEmpty())
	{
		return;
	}
	const float Ls = 19.0f;
	const FVector2D S = PlateSize(Label, Metres);
	const float X = float(Center.X - S.X * 0.5), Y = float(Center.Y - S.Y * 0.5);
	Pill(X - 1.5f, Y - 1.5f, float(S.X) + 3.0f, float(S.Y) + 3.0f, WithA(BRASS, 0.85f));
	Pill(X, Y, float(S.X), float(S.Y), WithA(PANEL, 0.88f));
	const float Ty = Y + (float(S.Y) - Ls * 1.3f) * 0.5f;
	const float Lw = TextW(Label, Ls, EFace::Title);
	Text(Label, X + 14.0f, Ty, Lw + 8.0f, Ls, WARM, EAlign::Left, 1.0f, false, EFace::Title);
	if (!Metres.IsEmpty())
	{
		Text(Metres, X + 14.0f + Lw + (Label.IsEmpty() ? 0.0f : Ls * 0.6f), Ty, TextW(Metres, Ls) + 8.0f, Ls, GOLD, EAlign::Left);
	}
}

bool ABakunawaHUD::MainMarkerOn() const
{
	return bMarker && CardT <= 0.0f && !bCallActive && !bEnded;
}

void ABakunawaHUD::DrawStory(float W, float H, float Dt)
{
	// the tracker and the marker show whenever the game sets them (day or night), not during THE CALL
	DrawTracker(W, H);
	DrawToast(W, H);   // under the tracker
	if (MainMarkerOn())
	{
		DrawMarker(W, H);
	}
	if (CardT > 0.0f)
	{
		const float A = FMath::Clamp((CardDur - CardT) / 0.4f, 0.0f, 1.0f) * FMath::Clamp(CardT / 0.6f, 0.0f, 1.0f);
		Rect(0, 0, W, H, FLinearColor(0.0f, 0.0f, 0.0f, 0.97f * A));
		Gradient(0, H * 0.34f - 60.0f, W, 120.0f, WithA(PANEL, 0.0f), WithA(PANEL, 0.9f * A), true);
		Gradient(0, H * 0.34f + 60.0f, W, 140.0f, WithA(PANEL, 0.9f * A), WithA(PANEL, 0.0f), true);
		CardWords(CardBig, CardSmall, H * 0.34f - 14.0f, W, 64.0f, A);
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

void ABakunawaHUD::Bar3(const TCHAR* Kit, const FBox2D& Dest, float CapPx, float CapDest, float Alpha)
{
	UTexture2D* Tex = KitTex(Kit);
	if (!Tex)
	{
		return;
	}
	const float Tw = float(Tex->GetSurfaceWidth());
	const double X0 = Dest.Min.X, X1 = Dest.Max.X, Y0 = Dest.Min.Y, Y1 = Dest.Max.Y;
	const double C = FMath::Min(double(CapDest), (X1 - X0) * 0.5);
	const float U = CapPx / Tw;
	Picture(Tex, FBox2D(FVector2D(X0, Y0), FVector2D(X0 + C, Y1)), FVector2D(0, 0), FVector2D(U, 1), Alpha);
	Picture(Tex, FBox2D(FVector2D(X0 + C, Y0), FVector2D(X1 - C, Y1)), FVector2D(U, 0), FVector2D(1.0f - U, 1), Alpha);
	Picture(Tex, FBox2D(FVector2D(X1 - C, Y0), FVector2D(X1, Y1)), FVector2D(1.0f - U, 0), FVector2D(1, 1), Alpha);
}

void ABakunawaHUD::Arc(FVector2D C, float R0, float R1, float Frac, const FLinearColor& Col)
{
	Frac = FMath::Clamp(Frac, 0.0f, 1.0f);
	if (Frac <= 0.0f)
	{
		return;
	}
	const int32 N = FMath::Max(2, FMath::CeilToInt(72.0f * Frac));
	TArray<FCanvasUVTri> Tris;
	Tris.Reserve(N * 2);
	for (int32 I = 0; I < N; ++I)
	{
		// clockwise from twelve o'clock (screen y points down)
		const double A0 = -UE_DOUBLE_HALF_PI + UE_DOUBLE_TWO_PI * Frac * I / N, A1 = -UE_DOUBLE_HALF_PI + UE_DOUBLE_TWO_PI * Frac * (I + 1) / N;
		const FVector2D D0(FMath::Cos(A0), FMath::Sin(A0)), D1(FMath::Cos(A1), FMath::Sin(A1));
		const FVector2D P00 = (C + D0 * R0) * Ui, P01 = (C + D0 * R1) * Ui, P10 = (C + D1 * R0) * Ui, P11 = (C + D1 * R1) * Ui;
		FCanvasUVTri T0;
		T0.V0_Pos = P00; T0.V1_Pos = P01; T0.V2_Pos = P11;
		T0.V0_Color = T0.V1_Color = T0.V2_Color = Col;
		FCanvasUVTri T1;
		T1.V0_Pos = P00; T1.V1_Pos = P11; T1.V2_Pos = P10;
		T1.V0_Color = T1.V1_Color = T1.V2_Color = Col;
		Tris.Add(T0);
		Tris.Add(T1);
	}
	FCanvasTriangleItem Item(Tris, GWhiteTexture);
	Item.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Item);
}

void ABakunawaHUD::DrawBoss(float W, float H, float Dt)
{
	const FBox2D B = HudLogic::TopLayout(W).Boss;
	const float Cx = float(B.GetCenter().X), Bw = float(B.GetSize().X), Y0 = float(B.Min.Y);
	// the name in spaced small caps between two gold lines that fade outward
	const FString Name = TEXT("B A K U N A W A");
	const float Ns = 16.0f, Nw = TextW(Name, Ns, EFace::Title);
	Text(Name, Cx - Nw * 0.5f - 10.0f, Y0, Nw + 20.0f, Ns, GOLD, EAlign::Center, 1.0f, true, EFace::Title);
	const float Ly = Y0 + Ns * 0.72f, Lw = FMath::Min(110.0f, Bw * 0.5f - Nw * 0.5f - 16.0f);
	Gradient(Cx - Nw * 0.5f - 12.0f - Lw, Ly, Lw, 1.5f, WithA(GOLD, 0.0f), GOLD, false);
	Gradient(Cx + Nw * 0.5f + 12.0f, Ly, Lw, 1.5f, GOLD, WithA(GOLD, 0.0f), false);
	// the bar: the Bakunawa's HP (IBALIK read the other way), red over its scales; a pale trail shows the last hits
	const float Fy = Y0 + 25.0f, Fh = 34.0f;
	const float Cap = 64.0f * Fh / 96.0f;                    // BossFrame's end caps: 64 of its 1024 x 96
	const float Wx0 = float(B.Min.X) + Cap * 0.92f, Wx1 = float(B.Max.X) - Cap * 0.92f;
	const float Wy0 = Fy + Fh * 27.0f / 96.0f, Wy1 = Fy + Fh * 73.0f / 96.0f, Wh = Wy1 - Wy0;   // its window
	const float Ww = Wx1 - Wx0;
	const float Hp = HudLogic::BossHp(CallMeter);
	HpTrail.Step(Hp, Dt);
	const float Now = GetWorld() ? GetWorld()->GetRealTimeSeconds() : 0.0f;
	const bool bTheCall = bCallActive && !bEnded;
	Rect(Wx0, Wy0, Ww, Wh, FLinearColor(0.012f, 0.004f, 0.008f, 0.95f));
	const float Tw = Ww * HpTrail.Shown, Mw = Ww * Hp;
	if (Tw > Mw + 0.5f)
	{
		Rect(Wx0 + Mw, Wy0, Tw - Mw, Wh, WithA(UiKit::Srgb(0xf6d9a8), 0.85f));   // the damage trail
	}
	if (Mw > 0.5f)
	{
		Gradient(Wx0, Wy0, Mw, Wh, UiKit::Srgb(0xf0604a), UiKit::Srgb(0x9e1c2c), true);
		if (UTexture2D* Scales = KitTex(TEXT("BossEaten")))
		{
			Picture(Scales, FBox2D(FVector2D(Wx0, Wy0), FVector2D(Wx0 + Mw, Wy1)), FVector2D(0, 0), FVector2D(Mw / (Wh * 8.0f), 1), 0.3f);
		}
		Gradient(Wx0, Wy0, Mw, Wh * 0.35f, FLinearColor(1.0f, 1.0f, 1.0f, 0.22f), FLinearColor(1.0f, 1.0f, 1.0f, 0.0f), true);   // a sheen
		if (MoonFlash > 0.0f)
		{
			Rect(Wx0, Wy0, Mw, Wh, FLinearColor(1.0f, 1.0f, 1.0f, 0.5f * MoonFlash));   // a drum wave landed
		}
		Rect(Wx0 + Mw - FMath::Min(2.0f, Mw), Wy0, FMath::Min(2.0f, Mw), Wh, UiKit::Srgb(0xffe2b8));   // the fill's bright edge
	}
	if (bTheCall)
	{
		const float Glow = 0.5f + 0.5f * FMath::Sin(Now * 6.0f);
		Rect(Wx0, Wy0, Ww, Wh, WithA(FMath::Lerp(GOLD, FLinearColor::White, 0.25f * Glow), 0.55f + 0.35f * Glow));   // 0 HP: THE CALL, the finishing blow
	}
	Bar3(TEXT("BossFrame"), FBox2D(FVector2D(B.Min.X, Fy), FVector2D(B.Max.X, Fy + Fh)), 64.0f, Cap, 1.0f);
	if (MoonFlash > 0.0f)
	{
		Gradient(Wx0, Fy + Fh, Ww, 8.0f, WithA(GOLD, 0.35f * MoonFlash), WithA(GOLD, 0.0f), true);
	}
	// under the bar: THE CALL, or the moon ("◐ Buwan 93%  ·  Eklipse 0:06"), red and pulsing when it is nearly gone
	const float Ty = Fy + Fh + 1.0f, Ts = 16.0f;
	if (bTheCall)
	{
		const float Glow = 0.5f + 0.5f * FMath::Sin(Now * 6.0f);
		Text(TEXT("ANG TAWAG · THE CALL!"), Cx - 200.0f, Ty, 400.0f, 17.0f, FMath::Lerp(GOLD, FLinearColor::White, 0.3f * Glow), EAlign::Center, 1.0f, true, EFace::Title);
		return;
	}
	const float Fill = HudLogic::BossFill(Eaten);
	FString Line = FString::Printf(TEXT("Buwan %d%%"), FMath::RoundToInt(Fill * 100.0f));
	if (EclipseSec >= 0.0f)
	{
		const int32 Sec = FMath::FloorToInt(EclipseSec);
		Line += FString::Printf(TEXT("  ·  Eklipse %d:%02d"), Sec / 60, Sec % 60);
	}
	const bool bLow = Fill < 0.3f && EclipseSec >= 0.0f;
	const float Pulse = bLow ? 0.5f + 0.5f * FMath::Sin(Now * 7.0f) : 0.0f;
	const FLinearColor Ink = bLow ? FMath::Lerp(UiKit::Srgb(0xff7a5c), UiKit::Srgb(0xffd0c0), Pulse) : WARM;
	const float LineW = TextW(Line, Ts), R = 8.0f, Gap = 8.0f;
	const float Lx = Cx - (LineW + R * 2.0f + Gap) * 0.5f;
	DrawMoonIcon(FVector2D(Lx + R, Ty + Ts * 0.65f), R, Eaten);
	Text(Line, Lx + R * 2.0f + Gap, Ty, LineW + 8.0f, Ts, Ink, EAlign::Left);
}

void ABakunawaHUD::DrawMoonIcon(FVector2D C, float R, float EatenNow)
{
	// one design-unit column at a time: the lit moon, with the serpent's dark shadow sliding in from the right
	const FLinearColor Lit = UiKit::Srgb(0xf3ead2), Dark = WithA(UiKit::Srgb(0x3a1220), 0.95f);
	Disc(C, R + 1.5f, WithA(UiKit::Srgb(0xf3ead2), 0.18f));   // a faint halo
	const int32 N = FMath::Max(1, FMath::CeilToInt(R * 2.0f));
	const float Step = R * 2.0f / float(N);
	for (int32 I = 0; I < N; ++I)
	{
		const float X = -R + (float(I) + 0.5f) * Step;
		const float Half = FMath::Sqrt(FMath::Max(0.0f, R * R - X * X));
		const float S = HudLogic::MoonShadowHalf(X, R, EatenNow);
		const float Cx = float(C.X) + X - Step * 0.5f;
		if (S >= Half - 1e-3f)
		{
			Rect(Cx, float(C.Y) - Half, Step, Half * 2.0f, Dark);
			continue;
		}
		if (S > 0.0f)
		{
			Rect(Cx, float(C.Y) - S, Step, S * 2.0f, Dark);
			Rect(Cx, float(C.Y) - Half, Step, Half - S, Lit);
			Rect(Cx, float(C.Y) + S, Step, Half - S, Lit);
		}
		else
		{
			Rect(Cx, float(C.Y) - Half, Step, Half * 2.0f, Lit);
		}
	}
}

void ABakunawaHUD::DrawBanner(float W, float H)
{
	if (BannerT.T <= 0.0f || BannerT.Text.IsEmpty())
	{
		return;
	}
	const float A = FMath::Clamp(BannerT.T / 0.6f, 0.0f, 1.0f);
	float S = 21.0f;
	float Tw = TextW(BannerT.Text, S);
	if (Tw + 220.0f > W - 40.0f)
	{
		S *= (W - 260.0f) / Tw;   // a long one shrinks to fit
		Tw = TextW(BannerT.Text, S);
	}
	const float Bh = S * 1.3f + 16.0f, Bw = Tw + 220.0f;
	const float X = W * 0.5f - Bw * 0.5f, Y = HudLogic::BannerY(X, TrackerBox, float(HudLogic::TopLayout(W).Boss.Max.Y));
	// the band in the banner's own hue (a warning reads red, THE CALL gold, the sea blue), fading at both ends
	const FLinearColor Band(BannerT.Color.R * 0.3f, BannerT.Color.G * 0.3f, BannerT.Color.B * 0.3f, 0.85f * A);
	const float Fade = Bw * 0.22f;
	Gradient(X, Y, Fade, Bh, WithA(Band, 0.0f), Band, false);
	Rect(X + Fade, Y, Bw - Fade * 2.0f, Bh, Band);
	Gradient(X + Bw - Fade, Y, Fade, Bh, Band, WithA(Band, 0.0f), false);
	if (UTexture2D* Orn = KitTex(TEXT("WarnEnd")))
	{
		const float Ow = 84.0f, Oh = 21.0f, Oy = Y + Bh * 0.5f - Oh * 0.5f, Tx0 = W * 0.5f - Tw * 0.5f;
		Picture(Orn, FBox2D(FVector2D(Tx0 - 12.0f - Ow, Oy), FVector2D(Tx0 - 12.0f, Oy + Oh)), FVector2D(0, 0), FVector2D(1, 1), A);
		Picture(Orn, FBox2D(FVector2D(Tx0 + Tw + 12.0f, Oy), FVector2D(Tx0 + Tw + 12.0f + Ow, Oy + Oh)), FVector2D(1, 0), FVector2D(0, 1), A);   // mirrored
	}
	const FLinearColor Ink = FMath::Lerp(BannerT.Color, FLinearColor::White, 0.5f);
	Text(BannerT.Text, X, Y + (Bh - S * 1.3f) * 0.5f, Bw, S, Ink, EAlign::Center, A);
}

void ABakunawaHUD::DrawToast(float W, float H)
{
	if (PopT.T <= 0.0f || PopT.Text.IsEmpty())
	{
		return;
	}
	const float A = FMath::Clamp(PopT.T / 0.4f, 0.0f, 1.0f);
	const float In = FMath::Clamp((1.4f - PopT.T) / 0.18f, 0.0f, 1.0f);   // slides in from the left
	// "GISING!  +2 villagers": the shout in the pop's colour, the rest warm
	FString Head = PopT.Text, Rest;
	const int32 Sp = PopT.Text.Find(TEXT("  "));
	if (Sp != INDEX_NONE)
	{
		Head = PopT.Text.Left(Sp);
		Rest = PopT.Text.Mid(Sp).TrimStart();
	}
	const float S = 19.0f, Th = 34.0f;
	const float Hw = TextW(Head, S), Rw = Rest.IsEmpty() ? 0.0f : TextW(Rest, S) + 8.0f;
	const float Tw = 14.0f + Hw + Rw + 70.0f;
	const float X = 32.0f - 24.0f * (1.0f - In);
	const float Y = (TrackerBox.bIsValid ? float(TrackerBox.Max.Y) : 120.0f) + 12.0f;
	Gradient(X, Y, Tw, Th, WithA(PANEL, 0.82f * A), WithA(PANEL, 0.0f), false);
	Rect(X, Y, 2.5f, Th, WithA(PopT.Color, A));
	const float Ty = Y + (Th - S * 1.3f) * 0.5f;
	Text(Head, X + 14.0f, Ty, Hw + 8.0f, S, FMath::Lerp(PopT.Color, FLinearColor::White, 0.25f), EAlign::Left, A);
	if (!Rest.IsEmpty())
	{
		Text(Rest, X + 14.0f + Hw + 8.0f, Ty, Rw + 8.0f, S, WARM, EAlign::Left, A);
	}
}

void ABakunawaHUD::Rule(float Cx, float Y, float HalfW, float Alpha)
{
	Gradient(Cx - HalfW, Y, HalfW - 10.0f, 1.5f, WithA(GOLD, 0.0f), WithA(GOLD, 0.85f * Alpha), false);
	Gradient(Cx + 10.0f, Y, HalfW - 10.0f, 1.5f, WithA(GOLD, 0.85f * Alpha), WithA(GOLD, 0.0f), false);
	Sprite(TEXT("QuestDiamond"), FVector2D(Cx, Y + 0.75f), FVector2D(18, 18), FLinearColor(1, 1, 1, Alpha));
}

void ABakunawaHUD::CardWords(const FString& Big, const FString& Small, float Y, float W, float BigS, float A)
{
	const float Bw = TextW(Big, BigS, EFace::Title);
	const float Half = FMath::Max(160.0f, Bw * 0.5f + 60.0f);
	Rule(W * 0.5f, Y, Half, A);
	Text(Big, 0, Y + 12.0f, W, BigS, FLinearColor(1.0f, 0.93f, 0.78f), EAlign::Center, A, true, EFace::Title);
	const float Ry = Y + 12.0f + BigS * 1.3f + 6.0f;
	Rule(W * 0.5f, Ry, Half, A);
	Text(Small, 0, Ry + 12.0f, W, 26, WithA(WARM, 0.9f), EAlign::Center, A, true, EFace::Italic);
}

int32 ABakunawaHUD::MenuButtons() const
{
	int32 N = 0;
	for (const Menu::FItem& It : MenuItems)
	{
		N += It.bCard ? 0 : 1;
	}
	return FMath::Max(N, 1);
}

float ABakunawaHUD::ChipW(const FString& Key, float Size) const
{
	const FString Kit = Glyphs::ChipKit(Key, Dev);
	if (Kit == TEXT("PadRound"))
	{
		return Size;
	}
	if (Kit == TEXT("PadTrigger"))
	{
		return FMath::Max(Size * 1.3f, TextW(Key, Size * 0.42f) + Size * 0.8f);
	}
	return Key == TEXT("CLICK") || Key == TEXT("LMB") ? Size * 0.78f : FMath::Max(Size, TextW(Key, Size * 0.5f) + Size * 0.55f);
}

void ABakunawaHUD::KeyHints(const TArray<FKeyHint>& Hints, float Cx, float Y)
{
	const float Cs = 28.0f, Ts = 16.0f, Gap = 26.0f;
	float Total = 0.0f;
	for (const FKeyHint& Hn : Hints)
	{
		Total += ChipW(Hn.Key, Cs) + 8.0f + (Hn.Label.IsEmpty() ? -8.0f : TextW(Hn.Label, Ts)) + Gap;
	}
	float X = Cx - (Total - Gap) * 0.5f;
	for (const FKeyHint& Hn : Hints)
	{
		X += Chip(Hn.Key, X, Y + Cs * 0.5f, Cs, 1.0f);
		if (Hn.Label.IsEmpty())
		{
			X += 6.0f;   // a chip pair (‹ ›) shares one label
			continue;
		}
		X += 8.0f;
		const float Tw = TextW(Hn.Label, Ts);
		Text(Hn.Label, X, Y + (Cs - Ts * 1.3f) * 0.5f, Tw + 8.0f, Ts, WARM, EAlign::Left);
		X += Tw + Gap;
	}
}

void ABakunawaHUD::DrawPause(float W, float H)
{
	Rect(0, 0, W, H, FLinearColor(0.004f, 0.005f, 0.012f, 0.62f));
	Gradient(0, 0, 600.0f, H, WithA(PANEL, 0.9f), WithA(PANEL, 0.0f), false);
	Text(TEXT("NAKAHINTO · PAUSED"), 75.0f, 276.0f, 500.0f, 18.0f, GOLD, EAlign::Left, 1.0f, true, EFace::Title);
	Gradient(75.0f, 306.0f, 260.0f, 1.5f, GOLD, WithA(GOLD, 0.0f), false);
	const TArray<FString> Items = MenuUi::PauseItems(PauseUi.bCanRestart);
	for (int32 I = 0; I < Items.Num(); ++I)
	{
		const FBox2D R = MenuUi::PauseRect(I, W);
		const bool bOn = I == PauseUi.Sel;
		const FVector2D S = R.GetSize();
		Gradient(R.Min.X, R.Min.Y, S.X, S.Y, bOn ? FLinearColor(0.94f, 0.78f, 0.44f, 0.24f) : WithA(PANEL, 0.9f), WithA(PANEL, 0.35f), false);
		Rect(R.Min.X, R.Min.Y, 3.0f, S.Y, bOn ? GOLD : WithA(GOLD, 0.33f));
		if (bOn)
		{
			Sprite(TEXT("QuestDiamond"), FVector2D(R.Max.X - 26.0f, R.GetCenter().Y), FVector2D(22, 22));
		}
		Text(Items[I], R.Min.X + 22.0f, R.Min.Y + (S.Y - 21.0f * 1.3f) * 0.5f, S.X - 40.0f, 21.0f, bOn ? FLinearColor::White : WARM, EAlign::Left);
	}
	KeyHints({ { Glyphs::Words(EAction::Back, Dev), TEXT("Ituloy · Resume") }, { Glyphs::Words(EAction::Select, Dev), TEXT("Piliin · Select") } }, 75.0f + 200.0f, H - 70.0f);
}

void ABakunawaHUD::DrawSettings(float W, float H)
{
	using namespace MenuUi;
	Rect(0, 0, W, H, FLinearColor(0.004f, 0.005f, 0.012f, 0.66f));
	const ABakunawaGame* Game = GameNow();
	const Settings::FSettings S = Game ? Game->Prefs : Settings::FSettings();
	const FBox2D P = SettingsPanel(W);
	Panel(TEXT("PanelGlass"), P, 96.0f, 30.0f, FLinearColor(0.42f, 0.44f, 0.58f, 0.97f));
	const float Cx = float(P.GetCenter().X);
	Text(TEXT("M G A   S E T T I N G"), float(P.Min.X), float(P.Min.Y) + 34.0f, float(P.GetSize().X), 24.0f, GOLD, EAlign::Center, 1.0f, true, EFace::Title);
	Rule(Cx, float(P.Min.Y) + 78.0f, 150.0f, 1.0f);
	static const TCHAR* En[ROWS] = { TEXT("Lane style"), TEXT("Button prompts"), TEXT("Beat timing"), TEXT("Volume") };
	static const TCHAR* Tl[ROWS] = { TEXT("Itsura ng kumpas"), TEXT("Mga pindutan"), TEXT("Kung huli ang tunog o ilaw"), TEXT("Lakas ng tunog") };
	for (int32 Rw = 0; Rw < ROWS; ++Rw)
	{
		const FBox2D R = SettingsRow(Rw, W);
		const bool bOn = Rw == SettingsUi.Row;
		if (bOn)
		{
			Gradient(R.Min.X, R.Min.Y, float(R.GetSize().X), float(R.GetSize().Y), FLinearColor(0.94f, 0.78f, 0.44f, 0.13f), FLinearColor(0.94f, 0.78f, 0.44f, 0.0f), false);
			Rect(R.Min.X, R.Min.Y, 3.0f, float(R.GetSize().Y), GOLD);
		}
		const float Ly = float(R.GetCenter().Y) - 22.0f;
		Text(En[Rw], float(R.Min.X) + 18.0f, Ly, 230.0f, 20.0f, bOn ? FLinearColor::White : WARM, EAlign::Left);
		Text(Tl[Rw], float(R.Min.X) + 18.0f, Ly + 26.0f, 230.0f, 14.0f, WithA(WARM, 0.68f), EAlign::Left, 1.0f, true, EFace::Italic);
	}
	// the lane cards: the real bases
	static const TCHAR* Cards[3] = { TEXT("A · Banig (default)"), TEXT("B · Narra wood"), TEXT("C · Night glass") };
	for (int32 I = 0; I < 3; ++I)
	{
		const FBox2D C = LaneCard(I, W);
		const bool bOn = int32(S.Lane) == I;
		const FVector2D Cs = C.GetSize();
		Pill(C.Min.X, C.Min.Y, Cs.X, Cs.Y, FLinearColor(0.02f, 0.025f, 0.05f, 0.92f));
		if (bOn)
		{
			Frame(C.Min.X, C.Min.Y, Cs.X, Cs.Y, GOLD, 2.0f);
		}
		else
		{
			Frame(C.Min.X, C.Min.Y, Cs.X, Cs.Y, WithA(GOLD, 0.27f), 1.0f);
		}
		const FBox2D Mini(FVector2D(C.Min.X + 14.0f, C.Min.Y + 14.0f), FVector2D(C.Max.X - 14.0f, C.Min.Y + 50.0f));
		Panel(UiKit::LaneBase(ELaneStyle(I)), Mini, 64.0f, 18.0f, FLinearColor::White);
		Text(Cards[I], C.Min.X, C.Min.Y + 60.0f, Cs.X, 15.0f, bOn ? GOLD : WARM, EAlign::Center);
	}
	// the prompts segments
	static const TCHAR* Segs[3] = { TEXT("Auto"), TEXT("Keyboard & mouse"), TEXT("Controller") };
	for (int32 I = 0; I < 3; ++I)
	{
		const FBox2D G = PromptSeg(I, W);
		const bool bOn = int32(S.Prompts) == I;
		const FVector2D Gs = G.GetSize();
		Rect(G.Min.X, G.Min.Y, Gs.X, Gs.Y, bOn ? GOLD : FLinearColor(0.02f, 0.025f, 0.05f, 0.92f));
		Frame(G.Min.X, G.Min.Y, Gs.X, Gs.Y, WithA(GOLD, 0.45f), 1.0f);
		Text(Segs[I], G.Min.X, G.Min.Y + (Gs.Y - 16.0f * 1.3f) * 0.5f, Gs.X, 16.0f, bOn ? FLinearColor(0.1f, 0.07f, 0.04f) : WARM, EAlign::Center, 1.0f, !bOn);
	}
	// the sliders: beat timing (+-200 ms) and volume (0..100%)
	for (const int32 Rw : { ROW_TIMING, ROW_VOLUME })
	{
		const FBox2D T = Slider(Rw, W);
		const float F = Rw == ROW_TIMING ? (S.OffsetMs + Settings::OFFSET_MAX_MS) / (2.0f * Settings::OFFSET_MAX_MS) : S.VolumePct / 100.0f;
		const float Yc = float(T.GetCenter().Y), Tw = float(T.GetSize().X);
		Pill(T.Min.X, Yc - 3.0f, Tw, 6.0f, FLinearColor(0.1f, 0.11f, 0.17f, 1.0f));
		if (Rw == ROW_VOLUME)
		{
			Pill(T.Min.X, Yc - 3.0f, FMath::Max(6.0f, Tw * F), 6.0f, WithA(GOLD, 0.85f));
		}
		else
		{
			Rect(T.Min.X + Tw * 0.5f - 1.0f, Yc - 9.0f, 2.0f, 18.0f, WithA(GOLD, 0.5f));   // 0 ms
		}
		const FVector2D K(T.Min.X + Tw * F, Yc);
		Disc(K, 12.0f, BRASS);
		Disc(K, 9.5f, FLinearColor(0.93f, 0.95f, 0.96f));
		const FString V = Rw == ROW_TIMING ? FString::Printf(TEXT("%+d ms"), S.OffsetMs) : FString::Printf(TEXT("%d%%"), S.VolumePct);
		Text(V, T.Max.X + 22.0f, Yc - 18.0f * 0.66f, 120.0f, 18.0f, GOLD, EAlign::Left);
	}
	// the test tap: while the timing row is picked the drum plays; each tap shows how far off it was
	if (SettingsUi.Row == ROW_TIMING)
	{
		FString Taps;
		int32 Sum = 0;
		for (const int32 Ms : TapMs)
		{
			Taps += FString::Printf(TEXT("%+d  "), Ms);
			Sum += Ms;
		}
		const FString Line = TapMs.Num() > 0
			? FString::Printf(TEXT("Test tap:  %s ms   ·   avg %+d"), *Taps.TrimEnd(), Sum / TapMs.Num())
			: FString(TEXT("Test tap: pumalo sa kumpas · tap J / click on the drum's beat"));
		Text(Line, float(P.Min.X), float(P.Max.Y) - 128.0f, float(P.GetSize().X), 16.0f, WithA(WARM, 0.85f), EAlign::Center);
	}
	KeyHints({ { Glyphs::Words(EAction::Back, Dev), TEXT("Bumalik · Back") }, { Glyphs::Words(EAction::Select, Dev), TEXT("Piliin · Select") }, { TEXT("‹"), TEXT("") }, { TEXT("›"), TEXT("Baguhin · Change") } }, Cx, float(P.Max.Y) - 82.0f);
}

ABakunawaGame* ABakunawaHUD::GameNow() const
{
	for (TActorIterator<ABakunawaGame> It(GetWorld()); It; ++It)
	{
		return *It;
	}
	return nullptr;
}

void ABakunawaHUD::DrawTracker(float W, float H)
{
	TrackerBox = FBox2D(ForceInit);
	if ((Objective.IsEmpty() && Awake < 0) || bCallActive || bEnded)
	{
		return;
	}
	const ABakunawaGame* Game = GameNow();
	const FString Title = Game ? HudLogic::TrackerTitle(Game->Mode, Game->Mode == EPlayMode::Day, Game->Day.Step) : FString();
	// the day's task carries its live count ("Light the village lamps  (2/4)"): the tracker says WHAT, Lola says how
	const bool bDay = Game && Game->Mode == EPlayMode::Day;
	const HudLogic::FObjective O = HudLogic::SplitObjective(bDay ? HudLogic::WithCount(Objective, HudLogic::DayCount(Game->Day.Step, Game->DayIn)) : Objective);
	const float X0 = 32.0f, Y0 = 26.0f, PadL = 20.0f, Indent = 28.0f, MaxW = 340.0f;
	const float TitleS = 15.0f, EnS = 22.0f, TlS = 16.0f;
	const float Tx = X0 + PadL + Indent;
	const float CountW = O.Count.IsEmpty() ? 0.0f : TextW(O.Count, EnS) + 10.0f;
	const TArray<FString> En = O.English.IsEmpty() ? TArray<FString>() : WrapText(O.English, FMath::Max(MaxW - CountW, MaxW * 0.6f), EnS);
	const TArray<FString> Tl = O.Tagalog.IsEmpty() ? TArray<FString>() : WrapText(O.Tagalog, MaxW, TlS, EFace::Italic);
	const float TitleY = Y0 + 12.0f;
	const float EnY = TitleY + (Title.IsEmpty() ? 0.0f : TitleS * 1.3f + 6.0f);
	const float TlY = EnY + En.Num() * EnS * 1.3f + 2.0f;
	// the night's Gising row: a house, "Gising", the count in gold, the frozen ones in ice blue
	const float RowS = 18.0f;
	const float RowY = TlY + Tl.Num() * TlS * 1.3f + (Tl.Num() > 0 ? 6.0f : 0.0f);
	const bool bRow = Awake >= 0;
	const FString RowA = TEXT("Gising"), RowB = FString::Printf(TEXT("%d/%d"), Awake, AwakeOf);
	const FString RowC = Frozen > 0 ? FString::Printf(TEXT("·  %d nanlalamig"), Frozen) : FString();
	const float RowW = bRow ? TextW(RowA, RowS) + 8.0f + TextW(RowB, RowS) + (RowC.IsEmpty() ? 0.0f : 12.0f + TextW(RowC, RowS)) : 0.0f;
	const float BoxH = (bRow ? RowY + RowS * 1.35f + 10.0f : TlY + Tl.Num() * TlS * 1.3f + 12.0f) - Y0;
	float Wide = TextW(Title, TitleS, EFace::Title);
	for (int32 I = 0; I < En.Num(); ++I)
	{
		Wide = FMath::Max(Wide, TextW(En[I], EnS) + (I == En.Num() - 1 ? CountW : 0.0f));
	}
	for (const FString& L : Tl)
	{
		Wide = FMath::Max(Wide, TextW(L, TlS, EFace::Italic));
	}
	Wide = FMath::Max(Wide, RowW);
	const float BoxW = PadL + Indent + Wide + 70.0f;
	TrackerBox = FBox2D(FVector2D(X0, Y0), FVector2D(X0 + BoxW, Y0 + BoxH));
	Gradient(X0, Y0, BoxW, BoxH, WithA(PANEL, 0.62f), WithA(PANEL, 0.0f), false);
	Rect(X0, Y0, 2.5f, BoxH, BRASS);
	if (!Title.IsEmpty())
	{
		Sprite(TEXT("MainTrack"), FVector2D(X0 + PadL + 10.0f, TitleY + TitleS * 0.66f), FVector2D(32, 32));   // the main marker's icon
		Text(Title, Tx, TitleY, 600.0f, TitleS, GOLD, EAlign::Left, 1.0f, true, EFace::Title);
	}
	Text(FString::Join(En, TEXT("\n")), Tx, EnY, MaxW, EnS, WARM, EAlign::Left);
	if (!O.Count.IsEmpty() && En.Num() > 0)
	{
		Text(O.Count, Tx + TextW(En.Last(), EnS) + 10.0f, EnY + (En.Num() - 1) * EnS * 1.3f, CountW + 10.0f, EnS, GOLD, EAlign::Left);
	}
	Text(FString::Join(Tl, TEXT("\n")), Tx, TlY, MaxW, TlS, WithA(WARM, 0.8f), EAlign::Left, 1.0f, true, EFace::Italic);
	if (bRow)
	{
		Sprite(TEXT("IconHouse"), FVector2D(X0 + PadL + 10.0f, RowY + RowS * 0.62f), FVector2D(24, 24));
		Text(RowA, Tx, RowY, TextW(RowA, RowS) + 8.0f, RowS, WARM, EAlign::Left);
		const float Bx = Tx + TextW(RowA, RowS) + 8.0f;
		Text(RowB, Bx, RowY, TextW(RowB, RowS) + 8.0f, RowS, GOLD, EAlign::Left);
		if (!RowC.IsEmpty())
		{
			Text(RowC, Bx + TextW(RowB, RowS) + 12.0f, RowY, TextW(RowC, RowS) + 8.0f, RowS, FLinearColor(0.62f, 0.82f, 1.0f), EAlign::Left);
		}
	}
}

float ABakunawaHUD::Chip(const FString& Key, float X, float Cy, float Size, float Alpha)
{
	const FString Kit = Glyphs::ChipKit(Key, Dev);
	if (Kit == TEXT("PadRound") || Kit == TEXT("PadTrigger"))
	{
		const float Pw = ChipW(Key, Size);
		const float Ks = Size * (Key.Len() > 2 ? 0.42f : 0.48f);
		Sprite(*Kit, FVector2D(X + Pw * 0.5f, Cy), FVector2D(Pw * 1.08f, Size * 1.08f), FLinearColor(1, 1, 1, Alpha));
		Text(Key, X, Cy - Ks * 0.7f, Pw, Ks, WARM, EAlign::Center, Alpha, false);
		return Pw;
	}
	if (Key == TEXT("CLICK") || Key == TEXT("LMB"))
	{
		const float Mw = Size * 0.78f;
		Sprite(TEXT("Mouse"), FVector2D(X + Mw * 0.5f, Cy), FVector2D(Size * 1.15f, Size * 1.15f), FLinearColor(1, 1, 1, Alpha));
		return Mw;
	}
	const float Ks = Size * 0.5f;
	const float Kw = FMath::Max(Size, TextW(Key, Ks) + Size * 0.55f);
	Panel(TEXT("KeyCap"), FBox2D(FVector2D(X, Cy - Size * 0.5f), FVector2D(X + Kw, Cy + Size * 0.5f)), 40.0f, Size * 0.3f, FLinearColor(1, 1, 1, Alpha));
	Text(Key, X, Cy - Ks * 0.72f, Kw, Ks, WARM, EAlign::Center, Alpha, false);
	return Kw;
}

void ABakunawaHUD::DrawPrompt(float W, float H)
{
	if (Prompt.IsEmpty())
	{
		return;
	}
	TArray<FString> Keys;
	const FString Rest = HudLogic::LeadKeys(Prompt, Keys);
	const TArray<FString> Row = HudLogic::KeyRow(Keys);   // [mouse] or [SPACE]
	const float S = 19.0f, ChipS = 28.0f, Ph = 40.0f, PadX = 16.0f, Gap = 6.0f, OrS = 15.0f;
	const auto ItemW = [&](const FString& It) { return It == HudLogic::KEY_OR ? TextW(It, OrS) : ChipW(It, ChipS); };
	const auto DrawRow = [&](float X, float Cy)
	{
		for (const FString& It : Row)
		{
			if (It == HudLogic::KEY_OR)
			{
				Text(It, X, Cy - OrS * 0.65f, TextW(It, OrS) + 8.0f, OrS, WithA(WARM, 0.75f), EAlign::Left);
				X += TextW(It, OrS) + Gap;
			}
			else
			{
				X += Chip(It, X, Cy, ChipS, 1.0f) + Gap;
			}
		}
		return X;
	};
	float ChipsW = 0.0f;
	for (const FString& It : Row)
	{
		ChipsW += ItemW(It) + Gap;
	}
	const float Tw = TextW(Rest, S);
	const float Pw = PadX * 2.0f + ChipsW + (Keys.Num() > 0 ? 4.0f : 0.0f) + Tw;
	if (!bLane && Keys.Num() > 0)
	{
		// an interaction (pull, relight): right of the centre, near your kid, on a dark plate with a brass edge that fades
		// out past the words (a plain hint with no key goes to the bottom pill: it is not about what is in front of you)
		const float Xi = FMath::Min(W * 0.5f + 70.0f, W - 24.0f - Pw - 40.0f), Yi = H * 0.5f + 40.0f;
		Rect(Xi, Yi, Pw, Ph, WithA(PANEL, 0.8f));
		Gradient(Xi + Pw, Yi, 48.0f, Ph, WithA(PANEL, 0.8f), WithA(PANEL, 0.0f), false);
		Rect(Xi, Yi, 2.5f, Ph, BRASS);
		const float Xk = DrawRow(Xi + PadX, Yi + Ph * 0.5f);
		Text(Rest, Xk + (Keys.Num() > 0 ? 4.0f : 0.0f), Yi + (Ph - S * 1.3f) * 0.5f, Tw + 10.0f, S, WARM, EAlign::Left);
		return;
	}
	const float X0 = W * 0.5f - Pw * 0.5f, Y0 = H - 58.0f;   // the lane's beat hint: under the lane
	Pill(X0, Y0, Pw, Ph, WithA(PANEL, 0.82f));
	const float X = DrawRow(X0 + PadX, Y0 + Ph * 0.5f);
	Text(Rest, X + (Keys.Num() > 0 ? 4.0f : 0.0f), Y0 + (Ph - S * 1.3f) * 0.5f, Tw + 10.0f, S, WARM, EAlign::Left);
}

void ABakunawaHUD::TextPair(const FString& A, const FLinearColor& Ca, const FString& B, const FLinearColor& Cb, float Cx, float Y, float Size, float Alpha)
{
	const float Wa = A.IsEmpty() ? 0.0f : TextW(A, Size), Wb = B.IsEmpty() ? 0.0f : TextW(B, Size);
	const float Gap = A.IsEmpty() || B.IsEmpty() ? 0.0f : Size * 0.45f;
	const float X = Cx - (Wa + Gap + Wb) * 0.5f;
	Text(A, X, Y, Wa + 8.0f, Size, Ca, EAlign::Left, Alpha);
	Text(B, X + Wa + Gap, Y, Wb + 8.0f, Size, Cb, EAlign::Left, Alpha);
}

void ABakunawaHUD::PictureCircle(UTexture2D* Tex, FVector2D C, float R, FVector2D UV0, FVector2D UV1, float Alpha)
{
	if (!Tex || !Tex->GetResource() || Alpha <= 0.0f || R <= 0.0f)
	{
		return;
	}
	constexpr int32 N = 40;
	const FVector2D Uc = (UV0 + UV1) * 0.5, Uh = (UV1 - UV0) * 0.5;
	const FLinearColor Col(1.0f, 1.0f, 1.0f, Alpha);
	TArray<FCanvasUVTri> Tris;
	Tris.Reserve(N);
	for (int32 I = 0; I < N; ++I)
	{
		const double A0 = 2.0 * UE_DOUBLE_PI * I / N, A1 = 2.0 * UE_DOUBLE_PI * (I + 1) / N;
		const FVector2D D0(FMath::Cos(A0), FMath::Sin(A0)), D1(FMath::Cos(A1), FMath::Sin(A1));
		FCanvasUVTri T;
		T.V0_Pos = C * Ui; T.V0_UV = Uc; T.V0_Color = Col;
		T.V1_Pos = (C + D0 * R) * Ui; T.V1_UV = Uc + D0 * Uh; T.V1_Color = Col;
		T.V2_Pos = (C + D1 * R) * Ui; T.V2_UV = Uc + D1 * Uh; T.V2_Color = Col;
		Tris.Add(T);
	}
	FCanvasTriangleItem Item(Tris, Tex->GetResource());
	Item.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Item);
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
		CardWords(Big ? Big : TEXT(""), Small ? Small : TEXT(""), 40.0f, W, 60.0f, A);
	}
	else if (bLegend)
	{
		const FString Head = TEXT("Ang Alamat ng Bakunawa · The Legend of the Bakunawa");
		const float Hw = TextW(Head, 17.0f, EFace::Title);
		Text(Head, 0, 22, W, 17, GOLD, EAlign::Center, A, true, EFace::Title);
		Gradient(W * 0.5f - Hw * 0.5f - 96.0f, 34.0f, 80.0f, 1.5f, WithA(GOLD, 0.0f), WithA(GOLD, 0.8f * A), false);
		Gradient(W * 0.5f + Hw * 0.5f + 16.0f, 34.0f, 80.0f, 1.5f, WithA(GOLD, 0.8f * A), WithA(GOLD, 0.0f), false);
	}
	// the parchment with its brass edge and sun-fan corners (the UI pass)
	Panel(TEXT("Parchment"), L.Box, 96.0f, 26.0f, FLinearColor(1.0f, 1.0f, 1.0f, 0.98f * A));
	if (L.Portrait.bIsValid)
	{
		// Lola, cut off below the knees by the screen's bottom edge, in front of the box's left end
		Picture(StoryTexture(Story::FacePath(Ln.Face)), L.Portrait, FVector2D::ZeroVector, L.PortraitUV1, A);
	}
	if (L.Ribbon.bIsValid)
	{
		// the red-lacquer ribbon with brass notched ends, the name in Cinzel
		const FVector2D R0 = L.Ribbon.Min, Rs = L.Ribbon.GetSize();
		Bar3(TEXT("Ribbon"), L.Ribbon, 64.0f, float(Rs.Y) * 0.5f, A);
		const float Ns = FMath::Min(20.0f, float(Rs.Y) * 0.56f);
		Text(TEXT("LOLA"), float(R0.X), float(R0.Y) + (float(Rs.Y) - Ns * 1.3f) * 0.5f, float(Rs.X), Ns, WARM, EAlign::Center, A, true, EFace::Title);
	}
	const float Tx = float(L.Text.Min.X), Ty = float(L.Text.Min.Y);
	Text(FString::Join(Tl, TEXT("\n")), Tx, Ty, Tw, Dialogue::PAGE_TL, INK, EAlign::Left, A, false);
	Text(FString::Join(En, TEXT("\n")), Tx, Ty + Tl.Num() * Dialogue::PAGE_TL * Dialogue::LINE_H + 6.0f, Tw, Dialogue::PAGE_EN, INK_EN, EAlign::Left, A, false);
	// the continue arrow, once a press can turn the page
	if (T >= Dialogue::ARROW_AFTER)
	{
		const float Aa = FMath::Clamp((T - Dialogue::ARROW_AFTER) / 0.2f, 0.0f, 1.0f);
		// the brass sun-arrow, bobbing gently
		const float Bob = 3.0f * FMath::Sin(T * 4.0f);
		const FVector2D C = L.Arrow.GetCenter() + FVector2D(0.0f, Bob);
		Sprite(TEXT("SunArrow"), C, FVector2D(38, 38), FLinearColor(1, 1, 1, Aa));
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
	const TArray<FString> En = WrapText(Ln.En, Tw, Dialogue::CORNER_EN, EFace::Italic);
	const Dialogue::FCornerLayout C = Dialogue::CornerLayout(W, H, Dialogue::LinesHeight(Tl.Num(), Dialogue::CORNER_TL, En.Num(), Dialogue::CORNER_EN) + HudLogic::CORNER_NAME_GAP);
	// the night-glass panel (drawn darker than the picture's blue), Lola's face round in the sun-ray portrait ring
	Panel(TEXT("PanelGlass"), C.Box, 96.0f, 22.0f, FLinearColor(0.42f, 0.45f, 0.6f, 0.93f * A));
	if (Ln.Face != ELolaFace::None)
	{
		const FVector2D Fc = C.Face.GetCenter();
		PictureCircle(StoryTexture(Story::FacePath(Ln.Face)), Fc, 41.0f, C.FaceUV0, C.FaceUV1, A);
		Sprite(TEXT("PortraitRing"), Fc, FVector2D(146, 146), FLinearColor(1, 1, 1, A));   // its hole is 0.277 of its size
	}
	// her name on the story pages' red-lacquer ribbon, on the box's top edge (the user: which Lola line is hers?)
	if (Ln.Face != ELolaFace::None)
	{
		const FBox2D Rb = HudLogic::CornerRibbon(C.Box, C.Text);
		const FVector2D Rs = Rb.GetSize();
		Bar3(TEXT("Ribbon"), Rb, 64.0f, float(Rs.Y) * 0.5f, A);
		const float Ns = float(Rs.Y) * 0.56f;
		Text(TEXT("LOLA"), float(Rb.Min.X), float(Rb.Min.Y) + (float(Rs.Y) - Ns * 1.3f) * 0.5f, float(Rs.X), Ns, WARM, EAlign::Center, A, true, EFace::Title);
	}
	const float Tx = float(C.Text.Min.X), Ty = float(C.Text.Min.Y) + HudLogic::CORNER_NAME_GAP;
	Text(FString::Join(Tl, TEXT("\n")), Tx, Ty, Tw, Dialogue::CORNER_TL, WARM, EAlign::Left, A, false);
	Text(FString::Join(En, TEXT("\n")), Tx, Ty + Tl.Num() * Dialogue::CORNER_TL * Dialogue::LINE_H + 6.0f, Tw, Dialogue::CORNER_EN, WithA(GOLD, 0.85f), EAlign::Left, A, false, EFace::Italic);
}
