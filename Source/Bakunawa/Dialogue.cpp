#include "Dialogue.h"

namespace
{
	FBox2D Box(float X, float Y, float W, float H)
	{
		return FBox2D(FVector2D(X, Y), FVector2D(X + W, Y + H));
	}

	// starting values, tuned on screenshots (plan Task 8)
	constexpr float PAGE_BOTTOM = 30.0f;     // the page box ends this far above the screen's bottom
	constexpr float PAGE_MIN_H = 130.0f;     // snug around one Tagalog and one English line (it was 180: half empty)
	constexpr float PAGE_PAD = 24.0f;        // text inset from the box's top and bottom
	constexpr float PAGE_RIGHT = 40.0f;      // the box ends this far from the screen's right edge
	constexpr float ARROW_ROOM = 70.0f;      // the text stops this far from the box's right edge (the arrow)
	constexpr float PORTRAIT_X = 20.0f;
	constexpr float PORTRAIT_H = 600.0f, PORTRAIT_MIN_H = 300.0f;
	constexpr float TEXT_WANT = 400.0f;      // a narrow window shrinks the portrait to keep the text this wide
	constexpr float TEXT_GAP = 22.0f;        // the text starts this far right of Lola's body
	constexpr float BOX_UNDER = 40.0f;       // the box's left end sits this far behind her body
	constexpr float NARRATOR_X = 120.0f;
	constexpr float CORNER_X = 20.0f, CORNER_W = 640.0f, CORNER_BOTTOM = 700.0f, CORNER_MIN_H = 120.0f, CORNER_PAD = 16.0f;
	constexpr float FACE = 104.0f;
}

namespace Dialogue
{
	bool TurnsPage(EPress P, float SinceOpen, float SincePrev)
	{
		switch (P)
		{
		case EPress::Key: return SinceOpen >= ARROW_AFTER;
		case EPress::Click: return SinceOpen >= ARROW_AFTER && SincePrev >= QUIET_GAP;
		default: return false;
		}
	}

	void FPageInput::Add(EPress Kind, double At)
	{
		Presses.Add({ Kind, float(At - LastBeatAt) });
		if (Kind != EPress::Key)
		{
			LastBeatAt = At;
		}
	}

	bool FPageInput::TakeTurn(float PageT, bool bKey)
	{
		bool bTurn = bKey && TurnsPage(EPress::Key, PageT, 0.0f);
		for (const FPress& P : Presses)
		{
			bTurn |= TurnsPage(P.Kind, PageT, P.SincePrev);
		}
		Presses.Reset();
		return bTurn;
	}

	FFit FitPicture(float W, float H)
	{
		FFit F;
		const float S = W / H;
		if (S > 16.0f / 9.0f)
		{
			// wider than the band: the band at full height, centred
			const float Bw = H * 16.0f / 9.0f;
			F.Dest = Box((W - Bw) * 0.5f, 0.0f, Bw, H);
			F.UV0 = FVector2D(0.0f, BAND_V0);
			F.UV1 = FVector2D(1.0f, 1.0f - BAND_V0);
			return F;
		}
		if (S < 4.0f / 3.0f)
		{
			// narrower than 4:3 (a half-screen browser): the sides are cropped no further than 4:3; the picture spans the
			// width at the top, dark below (the box covers the bottom anyway)
			const float U = (4.0f / 3.0f) / PIC_ASPECT;
			F.Dest = Box(0.0f, 0.0f, W, W * 0.75f);
			F.UV0 = FVector2D((1.0f - U) * 0.5f, 0.0f);
			F.UV1 = FVector2D(1.0f - (1.0f - U) * 0.5f, 1.0f);
			return F;
		}
		F.Dest = Box(0.0f, 0.0f, W, H);
		if (S >= PIC_ASPECT)
		{
			const float V = PIC_ASPECT / S;   // the part of the picture's height shown
			F.UV0 = FVector2D(0.0f, (1.0f - V) * 0.5f);
			F.UV1 = FVector2D(1.0f, 1.0f - (1.0f - V) * 0.5f);
		}
		else
		{
			const float U = S / PIC_ASPECT;   // the part of its width shown
			F.UV0 = FVector2D((1.0f - U) * 0.5f, 0.0f);
			F.UV1 = FVector2D(1.0f - (1.0f - U) * 0.5f, 1.0f);
		}
		return F;
	}

	void CountDownTimers(float& JudgeT, float& BannerT, float& PopT, float Dt, bool bPageUp)
	{
		JudgeT = FMath::Max(0.0f, JudgeT - Dt);
		PopT = FMath::Max(0.0f, PopT - Dt);
		if (!bPageUp)
		{
			BannerT = FMath::Max(0.0f, BannerT - Dt);
		}
	}

	EPageLook PageLook(const FLine& L)
	{
		if (L.Face == ELolaFace::None)
		{
			return EPageLook::Narrator;
		}
		return Story::PicShowsLola(L.Pic) ? EPageLook::Ribbon : EPageLook::Portrait;
	}

	float FaceReach(ELolaFace F, float V0, float V1)
	{
		// the right edge of the opaque pixels (alpha > 40) in each 0.02 band of rows, v 0 .. 0.76, rounded up: made
		// from StoryArt/Lola_<Face>.png by a PIL script (redo it if a portrait changes)
		constexpr int32 BANDS = 38;
		constexpr float STEP = 0.02f;
		static const float Reach[int32(ELolaFace::Count) - 1][BANDS] = {
			{ 0.53f, 0.60f, 0.62f, 0.65f, 0.66f, 0.66f, 0.90f, 0.91f, 0.92f, 0.92f, 0.90f, 0.88f, 0.87f, 0.84f, 0.84f, 0.83f, 0.82f, 0.82f, 0.82f, 0.82f, 0.82f, 0.80f, 0.80f, 0.78f, 0.75f, 0.70f, 0.71f, 0.72f, 0.73f, 0.74f, 0.74f, 0.72f, 0.72f, 0.70f, 0.71f, 0.71f, 0.71f, 0.70f },   // Smile
			{ 0.33f, 0.51f, 0.59f, 0.62f, 0.94f, 0.98f, 0.98f, 0.98f, 0.98f, 0.98f, 0.86f, 0.84f, 0.83f, 0.82f, 0.81f, 0.81f, 0.82f, 0.81f, 0.81f, 0.79f, 0.78f, 0.76f, 0.73f, 0.71f, 0.53f, 0.53f, 0.54f, 0.55f, 0.57f, 0.58f, 0.58f, 0.57f, 0.56f, 0.56f, 0.57f, 0.57f, 0.58f, 0.57f },   // Legend
			{ 0.83f, 0.85f, 0.86f, 0.86f, 0.85f, 0.84f, 0.88f, 0.90f, 0.91f, 0.91f, 0.91f, 0.90f, 0.92f, 0.92f, 0.91f, 0.84f, 0.84f, 0.83f, 0.83f, 0.83f, 0.82f, 0.80f, 0.78f, 0.70f, 0.71f, 0.72f, 0.72f, 0.74f, 0.75f, 0.75f, 0.75f, 0.74f, 0.73f, 0.73f, 0.74f, 0.74f, 0.74f, 0.73f },   // Determined
			{ 0.31f, 0.34f, 0.57f, 0.61f, 0.62f, 0.67f, 0.67f, 0.65f, 0.99f, 0.99f, 0.97f, 0.95f, 0.95f, 0.94f, 0.92f, 0.80f, 0.78f, 0.78f, 0.78f, 0.76f, 0.76f, 0.73f, 0.72f, 0.69f, 0.59f, 0.60f, 0.61f, 0.63f, 0.65f, 0.65f, 0.65f, 0.66f, 0.67f, 0.66f, 0.67f, 0.67f, 0.67f, 0.67f },   // Alarmed
			{ 0.23f, 0.27f, 0.28f, 0.56f, 0.89f, 0.92f, 0.93f, 0.93f, 0.92f, 0.89f, 0.87f, 0.86f, 0.84f, 0.84f, 0.84f, 0.84f, 0.85f, 0.85f, 0.85f, 0.82f, 0.81f, 0.75f, 0.74f, 0.75f, 0.75f, 0.75f, 0.75f, 0.75f, 0.77f, 0.78f, 0.79f, 0.80f, 0.78f, 0.76f, 0.76f, 0.73f, 0.73f, 0.73f },   // Joy
			{ 0.42f, 0.44f, 0.59f, 0.62f, 0.66f, 0.67f, 0.68f, 0.68f, 0.67f, 0.69f, 0.69f, 0.69f, 0.67f, 0.66f, 0.90f, 0.92f, 0.92f, 0.98f, 0.98f, 0.98f, 0.93f, 0.77f, 0.75f, 0.73f, 0.72f, 0.69f, 0.68f, 0.57f, 0.58f, 0.59f, 0.60f, 0.59f, 0.59f, 0.59f, 0.58f, 0.58f, 0.58f, 0.57f },   // Sad
		};
		const int32 Fi = int32(F) - 1;
		if (Fi < 0 || Fi >= int32(ELolaFace::Count) - 1)
		{
			return 0.0f;
		}
		const int32 B0 = FMath::Clamp(FMath::FloorToInt(FMath::Min(V0, V1) / STEP), 0, BANDS - 1);
		const int32 B1 = FMath::Clamp(FMath::CeilToInt(FMath::Max(V0, V1) / STEP) - 1, B0, BANDS - 1);
		float R = 0.0f;
		for (int32 B = B0; B <= B1; ++B)
		{
			R = FMath::Max(R, Reach[Fi][B]);
		}
		return R;
	}

	float PageWrapWidth(float W, float H, EPageLook Look, ELolaFace Face)
	{
		return float(PageLayout(W, H, PAGE_TALL_TEXT, Look, Face).Text.GetSize().X);
	}

	FPageLayout PageLayout(float W, float H, float TextH, EPageLook Look, ELolaFace Face)
	{
		FPageLayout L;
		const bool bPortrait = Look == EPageLook::Portrait;
		const float BoxH = FMath::Max(PAGE_MIN_H, TextH + 2.0f * PAGE_PAD);
		const float Y1 = H - PAGE_BOTTOM, Y0 = Y1 - BoxH;
		const float X1 = W - (bPortrait ? PAGE_RIGHT : NARRATOR_X);
		float TextX;
		if (!bPortrait)
		{
			L.Box = FBox2D(FVector2D(NARRATOR_X, Y0), FVector2D(X1, Y1));
			TextX = NARRATOR_X + 32.0f;
		}
		else
		{
			// the portrait shrinks in a narrow window so the text keeps TEXT_WANT (sized as if her body filled it)
			const float Room = W - PAGE_RIGHT - ARROW_ROOM - TEXT_GAP - PORTRAIT_X - TEXT_WANT;
			const float Ph = FMath::Clamp(Room / PORTRAIT_ASPECT, PORTRAIT_MIN_H, PORTRAIT_H);
			const float Pw = Ph * PORTRAIT_ASPECT;
			L.Portrait = Box(PORTRAIT_X, H - Ph, Pw, Ph);
			// the text starts just past her body on the rows the box covers (a taller box covers more of her)
			auto V = [&](float Y) { return FMath::Clamp((Y - (H - Ph)) / Ph, 0.0f, 1.0f) * PORTRAIT_V; };
			const float Body = PORTRAIT_X + Pw * FaceReach(Face, V(Y0), V(Y1));
			L.Box = FBox2D(FVector2D(FMath::Max(PORTRAIT_X, Body - BOX_UNDER), Y0), FVector2D(X1, Y1));
			TextX = Body + TEXT_GAP;
		}
		if (Look != EPageLook::Narrator)
		{
			L.Ribbon = Box(TextX, Y0 - 20.0f, 140.0f, 40.0f);
		}
		L.Text = FBox2D(FVector2D(TextX, Y0 + PAGE_PAD), FVector2D(X1 - ARROW_ROOM, Y1 - PAGE_PAD));
		L.Arrow = Box(X1 - 56.0f, Y1 - 52.0f, 36.0f, 36.0f);
		// right of the text column (it ends ARROW_ROOM before X1), over the arrow
		L.Counter = Box(X1 - ARROW_ROOM + 4.0f, Y1 - 80.0f, ARROW_ROOM - 12.0f, 24.0f);
		return L;
	}

	FCornerLayout CornerLayout(float W, float H, float TextH)
	{
		FCornerLayout C;
		const float X1 = CORNER_X + FMath::Min(CORNER_W, W - 2.0f * CORNER_X);
		const float BoxH = FMath::Max(CORNER_MIN_H, TextH + 2.0f * CORNER_PAD);
		const float Y0 = CORNER_BOTTOM - BoxH;
		C.Box = FBox2D(FVector2D(CORNER_X, Y0), FVector2D(X1, CORNER_BOTTOM));
		C.Face = Box(CORNER_X + 8.0f, Y0 + 8.0f, FACE, FACE);
		C.Text = FBox2D(FVector2D(C.Face.Max.X + 16.0f, Y0 + CORNER_PAD), FVector2D(X1 - 16.0f, CORNER_BOTTOM - CORNER_PAD));
		return C;
	}

	TArray<FBox2D> HudKeepOut(float W, float H)
	{
		const float Lx = W * 0.5f - LANE_W * 0.5f;
		return {
			FBox2D(FVector2D(Lx, H - LANE_UP - LANE_H * 0.5f - 30.0f), FVector2D(W * 0.5f + LANE_W * 0.5f, H - LANE_UP + LANE_H * 0.5f)),
			FBox2D(FVector2D(Lx - 236.0f, H - 138.0f), FVector2D(Lx - 16.0f, H - 99.0f)),
			FBox2D(FVector2D(W * 0.5f - 450.0f, H - 40.0f), FVector2D(W * 0.5f + 450.0f, H - 10.0f)),
			FBox2D(FVector2D(14.0f, 14.0f), FVector2D(14.0f + FMath::Min(W - 28.0f, 820.0f), 54.0f)),
		};
	}

	TArray<FString> Wrap(const FString& S, float MaxW, TFunctionRef<float(const FString&)> Measure)
	{
		TArray<FString> Words, Out;
		S.ParseIntoArray(Words, TEXT(" "), true);
		FString Cur;
		for (const FString& Word : Words)
		{
			if (Cur.IsEmpty())
			{
				Cur = Word;
				continue;
			}
			const FString Try = Cur + TEXT(" ") + Word;
			if (Measure(Try) <= MaxW)
			{
				Cur = Try;
			}
			else
			{
				Out.Add(Cur);
				Cur = Word;
			}
		}
		if (!Cur.IsEmpty())
		{
			Out.Add(Cur);
		}
		return Out;
	}

	float RoughWidth(const FString& S, float Size)
	{
		return S.Len() * Size * 0.6f;
	}

	float LinesHeight(int32 NTl, float TlSize, int32 NEn, float EnSize)
	{
		return NTl * TlSize * LINE_H + 6.0f + NEn * EnSize * LINE_H;
	}

	void FLinePlayer::Add(const FLine& L, double Clock)
	{
		Queue.Add({ L, Clock + L.NotBefore });
	}

	void FLinePlayer::Reset()
	{
		Queue.Reset();
		Turn();
	}

	bool FLinePlayer::SayNow(const FLine& L)
	{
		if (Shown.bPage || Shown.bCorner)
		{
			return false;
		}
		Shown = FShown();
		Shown.bCorner = true;
		Shown.Line = L;
		return true;
	}

	void FLinePlayer::Turn()
	{
		if (Shown.bPage)
		{
			Shown.bPage = false;
			SinceClose = 0.0f;
		}
	}

	bool FLinePlayer::Tick(float Dt, double Clock, bool bAutoTurn)
	{
		Shown.T += Dt;
		SinceClose += Dt;
		if (Shown.bCorner && Shown.T >= Shown.Line.Secs)
		{
			Shown.bCorner = false;
		}
		if (Shown.bPage && bAutoTurn && Shown.T >= Shown.Line.Secs)
		{
			Turn();
		}
		if (Shown.bPage || Queue.Num() == 0 || Queue[0].At > Clock)
		{
			return false;
		}
		const FLine L = Queue[0].Line;
		if (L.Kind == ELineKind::Page)
		{
			// a page opens at once, over any corner line
			Queue.RemoveAt(0);
			const bool bFollows = SinceClose < 0.1f;
			Shown = FShown();
			Shown.bPage = true;
			Shown.bFollows = bFollows;
			Shown.Line = L;
			return true;
		}
		if (!Shown.bCorner)
		{
			Queue.RemoveAt(0);
			Shown = FShown();
			Shown.bCorner = true;
			Shown.Line = L;
		}
		return false;
	}

	bool FLinePlayer::PagesLeft() const
	{
		return Shown.bPage || Queue.ContainsByPredicate([](const FQueuedLine& Q) { return Q.Line.Kind == ELineKind::Page; });
	}

	bool FLinePlayer::Busy() const
	{
		return Shown.bPage || Shown.bCorner || Queue.Num() > 0;
	}
}
