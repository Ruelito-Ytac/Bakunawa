// On-screen info (port of hud.gd): the Bakunawa's HP bar (the moon under it), the rhythm lane, judgments,
// banners, the 4 boxes of THE CALL, world labels (Zzz, TORCH OUT, names) and the end screen.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "Menu.h"
#include "BeatClock.h"
#include "Dialogue.h"
#include "UiKit.h"
#include "MenuUi.h"
#include "Glyphs.h"
#include "HudLogic.h"
#include "BakunawaHUD.generated.h"

class UFont;
class UTexture2D;

UCLASS()
class ABakunawaHUD : public AHUD
{
	GENERATED_BODY()

public:
	ABakunawaHUD();
	/** The HUD's typefaces (UI pass): Cinzel titles and small caps, Nunito text, Nunito italic second lines. */
	enum class EFace : uint8 { Title, Body, Italic };
	virtual void DrawHUD() override;
	// the pause menu and Settings (UI pass Task 10): the controller drives these, the HUD draws them
	bool bPauseOpen = false;
	bool bSettingsOpen = false;
	MenuUi::FPause PauseUi;
	MenuUi::FSettingsUi SettingsUi;
	TArray<int32> TapMs;   // the test tap's last offsets, ms (+ = late)
	/** A window point (pixels) in design units, and the last drawn design width. */
	FVector2D ToDesign(const FVector2D& ScreenPx) const { return Ui > 0.0f ? ScreenPx / Ui : ScreenPx; }
	float DesignWidth() const { return DesignW; }
	/** The title menu's buttons (not the coming-soon cards): what the D-pad steps through. */
	int32 MenuButtons() const;
	/** The rhythm lane's look: the game's Prefs.Lane, read every frame (a -LaneStyle= argument overrides it for shots). */
	ELaneStyle LaneStyle = ELaneStyle::Banig;

	float Eaten = 0.0f;
	float CallMeter = 0.0f;
	FString Info;   // the night's stats as text (kept for logs; the HUD draws the fields below)
	int32 Awake = -1, AwakeOf = 0, Frozen = 0;   // villagers awake / all / frozen in the dark (Awake -1: not a night)
	float EclipseSec = -1.0f;                    // time since the eclipse began (-1: not yet)
	/** A drum wave landed: the boss bar flashes (Strength 0..1) and fades over 0.4 s. The game calls it a few
	 *  times a second at most. */
	void PulseMoon(float Strength);
	FString Corner;
	FString Prompt;
	bool bCallActive = false;
	int32 CallMarks[4] = { 0, 0, 0, 0 };   // 0 waiting, 1 together, -1 missed
	int32 CallIndex = -1;
	bool bEnded = false;

	void Judge(const FString& Text, const FLinearColor& Col);

	// the rhythm lane (2026-12-15): circles slide right to left onto the hit point, one per drum beat. The game feeds
	// these every frame; the lane shows while bLane (you stand at the bell, a door that can be woken, THE CALL, a lesson)
	bool bLane = false;
	FString LaneLabel;            // what you play for: "Gising 2/5", "KAMPANA", "I-BA-LIK!"
	FBeatClock LaneBeat;
	double LaneClock = 0.0;
	double LaneShift = 0.0;       // ABakunawaGame::InputShift: a circle is on the hit point at beat time + this
	int32 LaneCallFirst = -1;     // THE CALL's first beat while it is on
	/** Your hit on beat Beat: a gold (PERFECT) or white (GOOD) burst at the hit point, grey for a MISS. */
	void LaneHit(int32 Beat, float Quality);
	void Banner(const FString& Text, const FLinearColor& Col, float Dur = 3.2f);
	/** Short centre pop, e.g. "GISING! +2". */
	void Pop(const FString& Text, const FLinearColor& Col);
	void ShowEnd(const FString& Title, const FString& Body);

	/** Title menu: when set, DrawHUD draws only the menu (logo, the two buttons, the coming-soon cards). */
	bool bMenu = false;
	TArray<Menu::FItem> MenuItems;
	/** The menu item under a point in viewport pixels, or -1. */
	int32 MenuHit(const FVector2D& ScreenPx) const;

	/** Story layer (Chapter 0). bStory = the day: the objective replaces the boss bar and the counts. */
	bool bStory = false;
	FString Objective;
	bool bMarker = false;
	FVector MarkerG = FVector::ZeroVector;   // Godot space: the gold diamond (or an edge arrow when off screen)
	FString MarkerLabel;
	bool bMarkerReach = false;   // the marked kid is within a pull's reach: the marker says CLICK!
	/** The marker's words: "CLICK!" in reach, else the name and flat distance (never under the pull's reach). */
	static FString MarkerText(const FString& Label, float FlatDistM, bool bInReach);
	/** A title card: the screen fades to black, a big word, its English under it (the chapter's unlock card). */
	void ShowCard(const FString& Big, const FString& Small, float Dur);
	/** Counts the card down. The game calls it every tick (a headless run never draws). */
	void TickStory(float Dt);
	bool IsCarding() const { return CardT > 0.0f; }
	/** Lola's line on screen (a story page or a corner line): the game sets it every tick; the HUD only draws it. */
	Dialogue::FShown Shown;

private:
	struct FTimedText { FString Text; FLinearColor Color = FLinearColor::White; float T = 0.0f; };
	FTimedText JudgeT, BannerT, PopT;
	FString EndTitle, EndBody;
	double LastDraw = -1.0;

	UPROPERTY() TObjectPtr<UFont> Font;   // Roboto: the fallback when a face font is missing
	UPROPERTY() TObjectPtr<UFont> FontTitle;
	UPROPERTY() TObjectPtr<UFont> FontBody;
	UPROPERTY() TObjectPtr<UFont> FontItalic;
	UFont* FontFor(EFace Face) const;
	UPROPERTY() TObjectPtr<UTexture2D> Logo;
	float DesignW = 1920.0f;   // last drawn design width
	void DrawMenu(float W, float H);
	/** Everything under the pause menu and Settings (the menu, a page, the play HUD, the end screen). */
	void DrawScreen(float W, float H, float Dt);
	/** The pause menu: the scene dimmed, a column of items on the left. */
	void DrawPause(float W, float H);
	/** Settings: the night-glass panel with the lane cards, prompts, beat timing (and its test tap) and volume. */
	void DrawSettings(float W, float H);
	/** The device the buttons are named for this frame (Settings' Prompts, else the last device used). */
	EDevice Dev = EDevice::KeyboardMouse;
	/** How wide Chip(Key, .., Size) draws. */
	float ChipW(const FString& Key, float Size) const;
	/** A footer of key hints: chips then words, centred on Cx. */
	struct FKeyHint { FString Key; FString Label; };
	void KeyHints(const TArray<FKeyHint>& Hints, float Cx, float Y);
	FString ShotUi;            // -OpenUi=pause|settings: drawn for screenshots only (nothing is paused)
	bool bShotUiRead = false;
	FString CardBig, CardSmall;
	float CardT = 0.0f, CardDur = 0.0f;
	void DrawStory(float W, float H, float Dt);
	void DrawMarker(float W, float H);
	/** The main task's marker is on screen this frame (DrawStory draws it): the world badges step back. */
	bool MainMarkerOn() const;
	/** The main marker's words ("Ilaw  16 m") on a dark plate with a brass rim, centred on Center; PlateSize is its size. */
	void PlateWords(const FString& Label, const FString& Metres, FVector2D Center);
	FVector2D PlateSize(const FString& Label, const FString& Metres);
	/** A story page: the painted picture, Lola's portrait, the cream box, the name ribbon, the continue arrow. */
	void DrawPage(float W, float H);
	/** A corner line: a small cream box with Lola's face, above the rhythm lane. */
	void DrawCorner(float W, float H);
	/** A smooth colour ramp over a rect (design units): C0 at the top (left), C1 at the bottom (right). */
	void Gradient(float X, float Y, float W, float H, const FLinearColor& C0, const FLinearColor& C1, bool bVertical);
	/** A story texture by path, loaded once (a missing one is remembered as null). */
	UTexture2D* StoryTexture(const FString& Path);
	UPROPERTY() TMap<FString, TObjectPtr<UTexture2D>> StoryTex;
	/** Draws part (UV0..UV1) of a texture into Dest (design units). */
	void Picture(UTexture2D* Tex, const FBox2D& Dest, const FVector2D& UV0, const FVector2D& UV1, float Alpha);
	/** A kit picture (UiKit, /Game/Bakunawa/UI/Kit/T_UI_<Name>), loaded once. */
	UTexture2D* KitTex(const TCHAR* Name);
	UPROPERTY() TMap<FName, TObjectPtr<UTexture2D>> KitTexCache;
	/** A kit picture centred on Center, Size big (design units), tinted, turned RotDeg clockwise. */
	void Sprite(const TCHAR* Kit, FVector2D Center, FVector2D Size, const FLinearColor& Tint = FLinearColor::White, float RotDeg = 0.0f);
	/** A kit picture 9-sliced into Dest: MarginPx of the picture's edge kept, DestMargin big on screen. */
	void Panel(const TCHAR* Kit, const FBox2D& Dest, float MarginPx, float DestMargin, const FLinearColor& Tint = FLinearColor::White);
	/** Word-wraps S at Size into lines no wider than MaxW (design units), measured like Text draws it. */
	TArray<FString> WrapText(const FString& S, float MaxW, float Size, EFace Face = EFace::Body) const;
	void Tri(const FVector2D& A, const FVector2D& B, const FVector2D& C, const FLinearColor& Col);
	void Padlock(float X, float Y, const FLinearColor& Col);
	/** The game actor (the HUD reads its mode, story step and player for the tracker, marker and labels). */
	class ABakunawaGame* GameNow() const;
	/** The quest tracker, top left: diamond + small-caps title, the English objective with its gold count, the
	 *  Tagalog in italics, on a fading night gradient with a brass edge. Hidden during THE CALL and the end. */
	void DrawTracker(float W, float H);
	/** The night's boss bar, top centre: BAKUNAWA, the moon's light eaten from the right, Buwan % and the eclipse time. */
	void DrawBoss(float W, float H, float Dt);
	/** The eaten-moon icon beside the "Buwan %" line: centre C, radius R. */
	void DrawMoonIcon(FVector2D C, float R, float Eaten);
	HudLogic::FHpTrail HpTrail;
	/** A banner as a band in its own hue across the upper middle, fading at both ends, with the WarnEnd ornaments. */
	void DrawBanner(float W, float H);
	/** A pop as a toast on the left under the tracker, with an edge in its colour. */
	void DrawToast(float W, float H);
	/** Three pieces of a kit picture across Dest: the end caps keep CapPx of the picture (CapDest wide), the middle stretches. */
	void Bar3(const TCHAR* Kit, const FBox2D& Dest, float CapPx, float CapDest, float Alpha);
	/** A ring segment from R0 to R1, clockwise from twelve o'clock, Frac of the way round. */
	void Arc(FVector2D C, float R0, float R1, float Frac, const FLinearColor& Col);
	/** A gold rule centred on Cx, HalfW each way, fading out at both ends, with a small diamond in the middle. */
	void Rule(float Cx, float Y, float HalfW, float Alpha);
	/** A title card's words: the Cinzel title between two gold rules, its English in italics under it. */
	void CardWords(const FString& Big, const FString& Small, float Y, float W, float BigS, float A);
	float MoonFlash = 0.0f;
	FBox2D TrackerBox = FBox2D(ForceInit);   // where the tracker was last drawn (design units): world tags keep out
	/** The bottom prompt: a night pill, glyph chips for the keys it starts with, then the words. */
	void DrawPrompt(float W, float H);
	/** One glyph chip (left edge X, centred on Cy, Size tall): the mouse for CLICK / LMB, else a keycap with the key
	 *  on it. Returns its width. */
	float Chip(const FString& Key, float X, float Cy, float Size, float Alpha);
	/** Two words on one centred line in two colours ("Kampana" cream, "3 m" gold). */
	void TextPair(const FString& A, const FLinearColor& Ca, const FString& B, const FLinearColor& Cb, float Cx, float Y, float Size, float Alpha);
	/** Part (UV0..UV1) of a texture drawn as a disc of radius R (a round portrait). */
	void PictureCircle(UTexture2D* Tex, FVector2D C, float R, FVector2D UV0, FVector2D UV1, float Alpha);

	float Ui = 1.0f;   // UI scale: 1 at 1080p

	enum class EAlign : uint8 { Left, Center, Right };
	void Text(const FString& S, float X, float Y, float W, float Size, const FLinearColor& Col, EAlign Align, float Alpha = 1.0f, bool bOutline = true, EFace Face = EFace::Body);
	void Rect(float X, float Y, float W, float H, const FLinearColor& Col);
	void Frame(float X, float Y, float W, float H, const FLinearColor& Col, float Thick);
	void Ring(const FVector2D& C, float R, const FLinearColor& Col, float Thick);
	void Disc(const FVector2D& C, float R, const FLinearColor& Col);
	/** A rounded bar (both ends half circles), design units. */
	void Pill(float X, float Y, float W, float H, const FLinearColor& Col);
	/** The width of S at Size in design units, measured like Text draws it. */
	float TextW(const FString& S, float Size, EFace Face = EFace::Body) const;
	void DrawLabels();
	void DrawLane(float W, float H, float Dt);
	/** The judge word (PERFECT gold, GOOD cream, MISS grey-red), above the lane's gong, without its ms. */
	void DrawJudge(float W, float H);
	struct FLaneHit { int32 Beat = 0; float Quality = 0.0f; double At = 0.0; };
	TArray<FLaneHit> LaneHits;
	float LaneAlpha = 0.0f;
};
