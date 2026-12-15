// Chapter 0's storybook dialogue (spec docs/superpowers/specs/2026-12-15-story-dialogue-design.md): the story page
// and corner-box layout, the picture's fit, the page-turn guard and the word wrap. Pure and tested
// (Tests/DialogueTests.cpp); design units like the rest of the HUD: 900 high, the width W follows the window's aspect.
#pragma once

#include "CoreMinimal.h"
#include "Story.h"

namespace Dialogue
{
	// ---- timing ----
	constexpr float FADE_IN = 0.3f;       // a page fades in
	constexpr float ARROW_AFTER = 0.8f;   // then its arrow shows; presses before it are dropped
	constexpr float QUIET_GAP = 0.8f;     // a click turns a page only after this long with no click or J / K

	// ---- the HUD's fixed parts (BakunawaHUD.cpp draws the rhythm lane from these) ----
	constexpr float LANE_W = 560.0f, LANE_H = 64.0f, LANE_UP = 120.0f;   // the lane's centre is at y H - LANE_UP

	// ---- text sizes (Godot px, like ABakunawaHUD::Text) ----
	constexpr float PAGE_TL = 30.0f, PAGE_EN = 22.0f, CORNER_TL = 24.0f, CORNER_EN = 18.0f, LINE_H = 1.3f;

	// ---- the pictures ----
	constexpr float PIC_ASPECT = 1.5f;                                    // the scenes are 1536x1024
	constexpr float BAND_V0 = 0.5f * (1.0f - PIC_ASPECT * 9.0f / 16.0f);  // the middle 16:9 rows: v BAND_V0 .. 1 - BAND_V0
	constexpr float PORTRAIT_V = 0.75f;                                   // a page shows the portrait's top 3/4 (cut below the knees)
	constexpr float PORTRAIT_ASPECT = (1024.0f / 1536.0f) / PORTRAIT_V;   // width / height of that part

	/** Space / Enter, a left click, J / K. */
	enum class EPress : uint8 { Key, Click, Beat };
	/** Does one press turn a page? SinceOpen: seconds the page has been up. SincePrev: seconds from the previous click
	 *  or J / K press (pages or not) to this one. Space / Enter: once the arrow shows. A click: once the arrow shows
	 *  and after a quiet gap, so clicks on the drum's beat (every 0.625 s at 96 BPM) never turn one. J / K: never. */
	bool TurnsPage(EPress P, float SinceOpen, float SincePrev);

	/** The presses a page can be turned by, in the order they came (the controller's Slate pre-processor adds them). */
	struct FPageInput
	{
		double LastBeatAt = -1.0e9;   // the latest click or J / K press, pages or not (real seconds)
		struct FPress { EPress Kind; float SincePrev; };
		TArray<FPress> Presses;       // this frame's clicks and J / K presses
		/** A click or J / K press at At (real seconds): its gap from the previous one, then it becomes the previous one. */
		void Add(EPress Kind, double At);
		/** Does anything this frame turn a page that has been up PageT seconds? bKey: Space or Enter this frame.
		 *  Empties Presses. */
		bool TakeTurn(float PageT, bool bKey);
	};

	/** Where a scene is drawn and which part of it: it covers the screen, but never crops into its middle 16:9 band;
	 *  on a screen wider than 16:9 it is the band at full height, centred, with dark strips beside it. */
	struct FFit { FBox2D Dest = FBox2D(ForceInit); FVector2D UV0 = FVector2D::ZeroVector, UV1 = FVector2D::UnitVector; };
	FFit FitPicture(float W, float H);

	/** A story page: the cream box along the bottom, Lola's portrait at the bottom left (cut off by the screen's
	 *  bottom edge), the name ribbon on the box's top edge, the continue arrow inside its bottom right. TextH: the
	 *  wrapped text's height; the box grows upward to fit it. A narrator page has no portrait and no ribbon
	 *  (their boxes are invalid). The text column's width does not depend on TextH. */
	struct FPageLayout
	{
		FBox2D Box = FBox2D(ForceInit), Text = FBox2D(ForceInit), Portrait = FBox2D(ForceInit), Ribbon = FBox2D(ForceInit), Arrow = FBox2D(ForceInit);
		FVector2D PortraitUV1 = FVector2D(1.0f, PORTRAIT_V);
	};
	FPageLayout PageLayout(float W, float H, float TextH, bool bNarrator);

	/** A corner line: a small cream box at the bottom left, above the rhythm lane, with Lola's head and shoulders. */
	struct FCornerLayout
	{
		FBox2D Box = FBox2D(ForceInit), Face = FBox2D(ForceInit), Text = FBox2D(ForceInit);
		FVector2D FaceUV0 = FVector2D(0.25f, 0.02f), FaceUV1 = FVector2D(0.75f, 0.35f);
	};
	FCornerLayout CornerLayout(float W, float H, float TextH);

	/** What a corner line must never cover: the rhythm lane with THE CALL's words, the judge word, the click prompt
	 *  and the objective bar. */
	TArray<FBox2D> HudKeepOut(float W, float H);

	/** Greedy word wrap at spaces into lines no wider than MaxW by Measure; a word longer than MaxW gets its own line. */
	TArray<FString> Wrap(const FString& S, float MaxW, TFunctionRef<float(const FString&)> Measure);
	/** A conservative width for Roboto (0.6 em a character): the tests, and the HUD when Slate cannot measure. */
	float RoughWidth(const FString& S, float Size);
	/** The height of NTl Tagalog lines and NEn English lines under them. */
	float LinesHeight(int32 NTl, float TlSize, int32 NEn, float EnSize);
}
