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
	constexpr float PAGE_TL = 34.0f, PAGE_EN = 25.0f, CORNER_TL = 24.0f, CORNER_EN = 18.0f, LINE_H = 1.3f;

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
	/** The HUD's timed words under a story page: the judge word and the pop keep counting down (else they flash, stale,
	 *  when the page closes); the banner waits (the night's Rise banner shows after its page). Never below 0. */
	void CountDownTimers(float& JudgeT, float& BannerT, float& PopT, float Dt, bool bPageUp);

	/** A story page: the cream box along the bottom, Lola's portrait at the bottom left (cut off by the screen's
	 *  bottom edge), the name ribbon on the box's top edge, the continue arrow inside its bottom right. TextH: the
	 *  wrapped text's height; the box grows upward to fit it. A narrator page has no portrait and no ribbon
	 *  (their boxes are invalid). The text column's width does not depend on TextH. */
	/** How a page looks: Lola's portrait beside the box; only her name ribbon (she is in the picture already); or a
	 *  card's narrator box (no portrait, no ribbon). */
	enum class EPageLook : uint8 { Portrait, Ribbon, Narrator };
	EPageLook PageLook(const FLine& L);
	/** How far right Lola's body reaches in her portrait, as a part of its width, between the image rows V0 and V1 (v
	 *  of the whole 1024x1536 picture; a page shows v 0 .. PORTRAIT_V). Measured from StoryArt/Lola_<Face>.png. */
	float FaceReach(ELolaFace F, float V0, float V1);
	/** The tallest page text: the HUD wraps the words once, to the column of a box this tall (a taller box covers more
	 *  of Lola, so its column is never wider than a shorter one's). */
	constexpr float PAGE_TALL_TEXT = 240.0f;
	float PageWrapWidth(float W, float H, EPageLook Look, ELolaFace Face);

	struct FPageLayout
	{
		FBox2D Box = FBox2D(ForceInit), Text = FBox2D(ForceInit), Portrait = FBox2D(ForceInit), Ribbon = FBox2D(ForceInit), Arrow = FBox2D(ForceInit);
		FBox2D Counter = FBox2D(ForceInit);   // the legend's "n / 6", over the arrow
		FVector2D PortraitUV1 = FVector2D(1.0f, PORTRAIT_V);
	};
	FPageLayout PageLayout(float W, float H, float TextH, EPageLook Look, ELolaFace Face);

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

	/** What is on screen of Lola's lines: the game fills it every tick, the HUD only draws it. */
	struct FShown
	{
		bool bPage = false;      // a story page is up
		bool bCorner = false;    // a corner line is showing (never both)
		bool bFollows = false;   // this page opened right after another closed: the HUD skips the picture's fade-in
		FLine Line = { TEXT(""), TEXT(""), 0.0f };
		float T = 0.0f;          // seconds it has been up
	};
	struct FQueuedLine { FLine Line; double At = 0.0; };

	/** Lola's lines, one after another: a page line opens a page that waits to be turned; a corner line shows for its
	 *  seconds; a line waits until its At; a page opening ends a corner line that is still showing. The game ticks it
	 *  (a headless run never draws, and the story waits on it). */
	struct FLinePlayer
	{
		TArray<FQueuedLine> Queue;
		FShown Shown;
		float SinceClose = 1.0e9f;   // seconds since a page last closed

		/** Queues L; it starts no earlier than Clock + L.NotBefore. */
		void Add(const FLine& L, double Clock);
		/** Drops the queue and closes a page; a corner line plays on. */
		void Reset();
		/** Shows a corner line now if nothing is showing; false otherwise (the queue is left alone). */
		bool SayNow(const FLine& L);
		/** Closes the page (nothing without one). */
		void Turn();
		/** Advances the line on screen and starts the next one; bAutoTurn (headless runs) turns a page after its
		 *  seconds. True on the tick a page opens. */
		bool Tick(float Dt, double Clock, bool bAutoTurn);
		/** A page is up or a page line is queued: the story step waits for these. */
		bool PagesLeft() const;
		/** Anything showing or queued. */
		bool Busy() const;
	};
}
