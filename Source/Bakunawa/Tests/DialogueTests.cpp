// The storybook dialogue (plan docs/superpowers/plans/2026-12-15-story-dialogue.md): the page and corner layout, the
// picture's fit, the page-turn guard, the word wrap and the line player.
#include "Misc/AutomationTest.h"
#include "Dialogue.h"
#include "Story.h"

#if WITH_AUTOMATION_TESTS

static constexpr EAutomationTestFlags DialogueFlags =
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter;

namespace
{
	constexpr float DH = 900.0f;
	// 16:9, 4:3, 2:1, 21:9 and a browser snapped to half a 16:9 screen (8:9)
	const float WIDTHS[] = { 1600.0f, 1200.0f, 1800.0f, 2100.0f, 800.0f };

	bool Inside(const FBox2D& B, float W, float H)
	{
		return B.bIsValid && B.Min.X >= -0.01f && B.Min.Y >= -0.01f && B.Max.X <= W + 0.01f && B.Max.Y <= H + 0.01f;
	}

	bool Overlaps(const FBox2D& A, const FBox2D& B)
	{
		return A.Min.X < B.Max.X && B.Min.X < A.Max.X && A.Min.Y < B.Max.Y && B.Min.Y < A.Max.Y;
	}

	float RoughHeight(const FLine& L, float TextW, float TlSize, float EnSize)
	{
		auto M = [](float Size) { return [Size](const FString& S) { return Dialogue::RoughWidth(S, Size); }; };
		const int32 NTl = Dialogue::Wrap(L.Tl, TextW, M(TlSize)).Num();
		const int32 NEn = Dialogue::Wrap(L.En, TextW, M(EnSize)).Num();
		return Dialogue::LinesHeight(NTl, TlSize, NEn, EnSize);
	}

	TArray<FLine> EveryLine()
	{
		TArray<FLine> All;
		for (int32 S = 0; S < int32(EStep::Done); ++S)
		{
			All.Append(Story::Lines(EStep(S)).GetData(), Story::Lines(EStep(S)).Num());
		}
		for (int32 T = 0; T < int32(ETip::Count); ++T)
		{
			All.Add(Story::Tip(ETip(T)));
		}
		All.Add(Story::MissLine());
		All.Add(Story::NightLine(ETip::Rise, 1));
		return All;
	}
}

// A page turns on Space / Enter once its arrow shows (0.8 s), on a click only after a quiet gap with no click or
// J / K (so a player clicking on the drum's beat never turns one), and never on J / K.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaDialoguePageTurn, "Bakunawa.Dialogue.PageTurn", DialogueFlags)
bool FBakunawaDialoguePageTurn::RunTest(const FString&)
{
	using Dialogue::EPress;
	TestFalse(TEXT("Space before the arrow"), Dialogue::TurnsPage(EPress::Key, 0.79f, 1.0e9f));
	TestTrue(TEXT("Space once the arrow shows, whatever came before"), Dialogue::TurnsPage(EPress::Key, 0.8f, 0.0f));
	TestFalse(TEXT("a click before the arrow"), Dialogue::TurnsPage(EPress::Click, 0.5f, 1.0e9f));
	TestTrue(TEXT("a lone click after the arrow"), Dialogue::TurnsPage(EPress::Click, 0.9f, 1.0e9f));
	TestFalse(TEXT("a click on the beat"), Dialogue::TurnsPage(EPress::Click, 2.0f, 0.625f));
	TestFalse(TEXT("J / K never"), Dialogue::TurnsPage(EPress::Beat, 5.0f, 1.0e9f));

	// 96 BPM: the 4th pull's click opens the legend on the same frame, and the player keeps clicking on every beat
	Dialogue::FPageInput In;
	const double Open = 100.0;
	double T = Open;
	bool bAny = false;
	for (; T <= Open + 10.0; T += 0.625)
	{
		In.Add(EPress::Click, T);
		bAny |= In.TakeTurn(float(T - Open), false);
	}
	TestFalse(TEXT("clicks on the beat never turn the page"), bAny);
	const double Last = T - 0.625;
	In.Add(EPress::Click, Last + 0.9);
	TestTrue(TEXT("one click after a pause does"), In.TakeTurn(float(Last + 0.9 - Open), false));

	Dialogue::FPageInput Mix;
	Mix.Add(EPress::Beat, 10.0);
	TestFalse(TEXT("a K press does not turn"), Mix.TakeTurn(5.0f, false));
	Mix.Add(EPress::Click, 10.5);
	TestFalse(TEXT("a click 0.5 s after a K press does not turn"), Mix.TakeTurn(5.5f, false));
	Mix.Add(EPress::Click, 12.0);
	TestEqual(TEXT("presses wait for the frame"), Mix.Presses.Num(), 1);
	TestTrue(TEXT("a click after a quiet 1.5 s does"), Mix.TakeTurn(7.0f, false));
	TestEqual(TEXT("taking the turn empties the presses"), Mix.Presses.Num(), 0);
	TestTrue(TEXT("Space turns it with no press at all"), Mix.TakeTurn(7.0f, true));
	TestFalse(TEXT("nothing pressed: no turn"), Mix.TakeTurn(7.0f, false));

	// the controller adds every click and J / K press, page or not, and empties the presses every frame: the last
	// pull's click (no page up yet) still blocks a click 0.3 s later on the page it opened
	Dialogue::FPageInput Between;
	Between.Add(EPress::Click, 50.0);
	Between.Presses.Reset();
	Between.Add(EPress::Click, 50.3);
	TestFalse(TEXT("a click right after the last pull's click"), Between.TakeTurn(5.0f, false));
	return true;
}

// The picture covers the screen, but the middle 16:9 band (the moons, the serpent's arc, the faces) is never cropped:
// wider windows show the band's full height and leave dark strips at the sides.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaDialogueFit, "Bakunawa.Dialogue.Fit", DialogueFlags)
bool FBakunawaDialogueFit::RunTest(const FString&)
{
	TestEqual(TEXT("the band of a 3:2 picture"), Dialogue::BAND_V0, 0.078125f);
	for (float W : WIDTHS)
	{
		const FString Name = FString::Printf(TEXT("W %.0f"), W);
		const Dialogue::FFit F = Dialogue::FitPicture(W, DH);
		TestTrue(Name + TEXT(": the band's top is shown"), F.UV0.Y <= Dialogue::BAND_V0 + 1e-4f);
		TestTrue(Name + TEXT(": the band's bottom is shown"), F.UV1.Y >= 1.0f - Dialogue::BAND_V0 - 1e-4f);
		TestTrue(Name + TEXT(": drawn on screen"), Inside(F.Dest, W, DH));
		TestTrue(Name + TEXT(": UVs in the picture"), F.UV0.X >= 0.0f && F.UV0.Y >= 0.0f && F.UV1.X <= 1.0f && F.UV1.Y <= 1.0f
			&& F.UV0.X < F.UV1.X && F.UV0.Y < F.UV1.Y);
		// the picture is never stretched: the UV window has the drawn box's aspect
		const FVector2D Size = F.Dest.GetSize();
		const float UvAspect = float((F.UV1.X - F.UV0.X) * Dialogue::PIC_ASPECT / (F.UV1.Y - F.UV0.Y));
		TestTrue(Name + TEXT(": not stretched"), FMath::IsNearlyEqual(UvAspect, float(Size.X / Size.Y), 1e-3f));
		// final review: the sides are never cropped past 4:3 (a half-screen 8:9 browser lost Legend 1's seventh moon)
		TestTrue(Name + TEXT(": at least the middle 4:3 of the width"), F.UV1.X - F.UV0.X >= (4.0f / 3.0f) / Dialogue::PIC_ASPECT - 1e-4f);
		if (W / DH < 4.0f / 3.0f - 1e-4f)
		{
			TestTrue(Name + TEXT(": narrower than 4:3: the full width, at the top"), F.Dest.Min.Equals(FVector2D::ZeroVector, 0.01)
				&& FMath::IsNearlyEqual(float(Size.X), W, 0.01f));
		}
		else if (W / DH <= 16.0f / 9.0f + 1e-4f)
		{
			TestTrue(Name + TEXT(": covers the screen"), F.Dest.Min.Equals(FVector2D::ZeroVector, 0.01) && F.Dest.Max.Equals(FVector2D(W, DH), 0.01));
		}
		else
		{
			TestTrue(Name + TEXT(": the band fills the height"), FMath::IsNearlyEqual(float(Size.Y), DH, 0.01f));
			TestTrue(Name + TEXT(": 16:9 wide"), FMath::IsNearlyEqual(float(Size.X), DH * 16.0f / 9.0f, 0.01f));
			TestTrue(Name + TEXT(": centred"), FMath::IsNearlyEqual(float(F.Dest.Min.X), W - float(F.Dest.Max.X), 0.01f));
			TestTrue(Name + TEXT(": the whole width"), F.UV0.X == 0.0f && F.UV1.X == 1.0f);
		}
	}
	const Dialogue::FFit F43 = Dialogue::FitPicture(1200.0f, DH);
	TestTrue(TEXT("4:3 crops the sides evenly"), FMath::IsNearlyEqual(float(F43.UV0.X), float(1.0 - F43.UV1.X), 1e-5f) && F43.UV0.X > 0.0f);
	TestTrue(TEXT("4:3 keeps the whole height"), F43.UV0.Y == 0.0f && F43.UV1.Y == 1.0f);
	return true;
}

// The page and the corner box stay on screen at every aspect; the corner box never covers the rhythm lane, the judge
// word, the click prompt or the objective; every line of the game fits its box once wrapped.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaDialogueLayout, "Bakunawa.Dialogue.Layout", DialogueFlags)
bool FBakunawaDialogueLayout::RunTest(const FString&)
{
	const TArray<FLine> All = EveryLine();
	const ELolaFace Faces[] = { ELolaFace::Smile, ELolaFace::Legend, ELolaFace::Determined, ELolaFace::Alarmed, ELolaFace::Joy, ELolaFace::Sad };
	// which page look a line gets: a card is the narrator's; Lola's portrait only when the picture does not show her
	// already (the user: "its weird to have 2 lolas" on the bangka page)
	TestTrue(TEXT("a card page: the narrator"), Dialogue::PageLook({ TEXT(""), TEXT(""), 0.0f, ELineKind::Page, ELolaFace::None, EStoryPic::Card_Hapon }) == Dialogue::EPageLook::Narrator);
	TestTrue(TEXT("Lola pulls the bangka in the picture: no portrait"), Dialogue::PageLook({ TEXT(""), TEXT(""), 0.0f, ELineKind::Page, ELolaFace::Smile, EStoryPic::Beat_PullBangka }) == Dialogue::EPageLook::Ribbon);
	TestTrue(TEXT("seven moons: Lola's portrait"), Dialogue::PageLook({ TEXT(""), TEXT(""), 0.0f, ELineKind::Page, ELolaFace::Legend, EStoryPic::Legend_1_SevenMoons }) == Dialogue::EPageLook::Portrait);
	for (EStoryPic P : { EStoryPic::Beat_PullBangka, EStoryPic::Legend_4_Noise, EStoryPic::Legend_6_SpatOut, EStoryPic::Night_Eclipse, EStoryPic::Night_Win, EStoryPic::Night_Lose })
	{
		TestTrue(FString::Printf(TEXT("%s shows Lola"), Story::PicName(P)), Story::PicShowsLola(P));
	}
	for (EStoryPic P : { EStoryPic::Beat_Caloy, EStoryPic::Beat_Shadow, EStoryPic::Legend_1_SevenMoons, EStoryPic::Legend_5_Together })
	{
		TestFalse(FString::Printf(TEXT("%s does not show Lola"), Story::PicName(P)), Story::PicShowsLola(P));
	}
	TestTrue(TEXT("Smile's body reaches past her middle"), Dialogue::FaceReach(ELolaFace::Smile, 0.5f, 0.7f) > 0.6f && Dialogue::FaceReach(ELolaFace::Smile, 0.5f, 0.7f) < 0.8f);

	for (float W : WIDTHS)
	{
		const FString Name = FString::Printf(TEXT("W %.0f"), W);
		struct FCase { Dialogue::EPageLook Look; ELolaFace Face; };
		TArray<FCase> Cases = { { Dialogue::EPageLook::Narrator, ELolaFace::None }, { Dialogue::EPageLook::Ribbon, ELolaFace::Smile } };
		for (ELolaFace F : Faces)
		{
			Cases.Add({ Dialogue::EPageLook::Portrait, F });
		}
		for (const FCase& K : Cases)
		{
			const FString N = FString::Printf(TEXT("%s look %d face %d"), *Name, int32(K.Look), int32(K.Face));
			for (float Th : { 0.0f, 90.0f, 160.0f, Dialogue::PAGE_TALL_TEXT })
			{
				const FString NT = FString::Printf(TEXT("%s text %.0f"), *N, Th);
				const Dialogue::FPageLayout L = Dialogue::PageLayout(W, DH, Th, K.Look, K.Face);
				TestTrue(NT + TEXT(": box on screen"), Inside(L.Box, W, DH));
				TestTrue(NT + TEXT(": text on screen"), Inside(L.Text, W, DH));
				TestTrue(NT + TEXT(": arrow on screen"), Inside(L.Arrow, W, DH));
				TestTrue(NT + TEXT(": arrow in the box"), L.Box.IsInside(L.Arrow));
				TestTrue(NT + TEXT(": text in the box"), L.Box.IsInside(L.Text.Min) && L.Box.IsInside(L.Text.Max));
				TestFalse(NT + TEXT(": text clear of the arrow"), Overlaps(L.Text, L.Arrow));
				// the legend's "n / 6" sits in the arrow's column, over it: never on a long last line of text
				TestTrue(NT + TEXT(": page counter in the box"), L.Box.IsInside(L.Counter));
				TestFalse(NT + TEXT(": text clear of the page counter"), Overlaps(L.Text, L.Counter));
				TestFalse(NT + TEXT(": page counter clear of the arrow"), Overlaps(L.Counter, L.Arrow));
				// the words are wrapped once, to the tallest page's column: every shorter page's column is as wide
				TestTrue(NT + TEXT(": the wrap width fits the column"), L.Text.GetSize().X >= Dialogue::PageWrapWidth(W, DH, K.Look, K.Face) - 0.01f);
				if (K.Look != Dialogue::EPageLook::Portrait)
				{
					TestFalse(NT + TEXT(": no portrait"), L.Portrait.bIsValid);
					TestEqual(NT + TEXT(": a ribbon only when Lola speaks"), L.Ribbon.bIsValid, K.Look == Dialogue::EPageLook::Ribbon);
					TestTrue(NT + TEXT(": wide text"), L.Text.GetSize().X >= 380.0f);
				}
				else
				{
					TestTrue(NT + TEXT(": ribbon on screen"), Inside(L.Ribbon, W, DH));
					TestTrue(NT + TEXT(": portrait's top and left on screen"), L.Portrait.bIsValid && L.Portrait.Min.X >= 0.0f && L.Portrait.Min.Y >= 0.0f);
					TestTrue(NT + TEXT(": portrait reaches the bottom"), L.Portrait.Max.Y >= DH - 0.01f);
					const float Ph = float(L.Portrait.GetSize().Y), Pw = float(L.Portrait.GetSize().X);
					TestTrue(NT + TEXT(": portrait never below 300"), Ph >= 300.0f - 0.01f);
					if (W >= 1200.0f)
					{
						TestTrue(NT + TEXT(": portrait 600 high"), FMath::IsNearlyEqual(Ph, 600.0f, 0.01f));
					}
					// the text starts just past her body on the box's rows: no empty cream strip beside her (the user:
					// "too much spacing"), and the box's left end is behind her
					auto V = [&](double Y) { return float((Y - L.Portrait.Min.Y) / Ph) * Dialogue::PORTRAIT_V; };
					const float Body = float(L.Portrait.Min.X) + Pw * Dialogue::FaceReach(K.Face, V(L.Box.Min.Y), V(L.Box.Max.Y));
					TestTrue(FString::Printf(TEXT("%s: text %.0f clear of her body %.0f"), *NT, L.Text.Min.X, Body), L.Text.Min.X >= Body + 16.0f - 0.01f);
					TestTrue(FString::Printf(TEXT("%s: text %.0f close to her body %.0f"), *NT, L.Text.Min.X, Body), L.Text.Min.X <= Body + 40.0f);
					TestTrue(NT + TEXT(": the box starts behind her"), L.Box.Min.X <= Body && L.Box.Min.X >= L.Portrait.Min.X);
					TestTrue(NT + TEXT(": ribbon on the box's top edge"), L.Ribbon.Min.Y < L.Box.Min.Y && L.Box.Min.Y < L.Ribbon.Max.Y);
					const float Tw = float(L.Text.GetSize().X);
					const float WantTw = W >= 1600.0f ? 820.0f : W >= 1200.0f ? 500.0f : 380.0f;
					TestTrue(FString::Printf(TEXT("%s: text %.0f wide >= %.0f"), *NT, Tw, WantTw), Tw >= WantTw);
				}
				if (K.Look == Dialogue::EPageLook::Ribbon)
				{
					TestTrue(NT + TEXT(": ribbon on the box's top edge"), L.Ribbon.Min.Y < L.Box.Min.Y && L.Box.Min.Y < L.Ribbon.Max.Y);
				}
			}
			// one Tagalog line and one English line: a snug box (it was 180 high, half of it empty)
			const Dialogue::FPageLayout Two = Dialogue::PageLayout(W, DH, Dialogue::LinesHeight(1, Dialogue::PAGE_TL, 1, Dialogue::PAGE_EN), K.Look, K.Face);
			TestTrue(FString::Printf(TEXT("%s: a two-line box is %.0f <= 140 high"), *N, Two.Box.GetSize().Y), Two.Box.GetSize().Y <= 140.0f);
		}
		const Dialogue::FCornerLayout C = Dialogue::CornerLayout(W, DH, 0.0f);
		TestTrue(Name + TEXT(": corner box on screen"), Inside(C.Box, W, DH));
		TestTrue(Name + TEXT(": corner box ends by y 700"), C.Box.Max.Y <= 700.0f + 0.01f);
		TestTrue(Name + TEXT(": face in the box"), C.Box.IsInside(C.Face.Min) && C.Box.IsInside(C.Face.Max));
		TestFalse(Name + TEXT(": text clear of the face"), Overlaps(C.Text, C.Face));
		const TArray<FBox2D> Keep = Dialogue::HudKeepOut(W, DH);
		TestEqual(Name + TEXT(": lane, judge, prompt, objective"), Keep.Num(), 4);
		for (const FBox2D& K : Keep)
		{
			TestFalse(Name + TEXT(": corner box clear of the HUD"), Overlaps(C.Box, K));
		}

		// every line, wrapped: the box grows upward and still fits
		for (const FLine& Ln : All)
		{
			const FString LName = FString::Printf(TEXT("%s '%s'"), *Name, Ln.En);
			if (Ln.Kind == ELineKind::Corner)
			{
				const float Th = RoughHeight(Ln, float(C.Text.GetSize().X), Dialogue::CORNER_TL, Dialogue::CORNER_EN);
				const Dialogue::FCornerLayout G = Dialogue::CornerLayout(W, DH, Th);
				TestTrue(LName + TEXT(": the text fits its corner box"), G.Text.GetSize().Y >= Th - 0.01f && G.Box.IsInside(G.Text.Min) && G.Box.IsInside(G.Text.Max));
				TestTrue(LName + TEXT(": grown corner box on screen"), Inside(G.Box, W, DH));
				for (const FBox2D& K : Keep)
				{
					TestFalse(LName + TEXT(": grown corner box clear of the HUD"), Overlaps(G.Box, K));
				}
			}
			else
			{
				const Dialogue::EPageLook Look = Dialogue::PageLook(Ln);
				const float Th = RoughHeight(Ln, Dialogue::PageWrapWidth(W, DH, Look, Ln.Face), Dialogue::PAGE_TL, Dialogue::PAGE_EN);
				TestTrue(LName + TEXT(": no taller than the tallest page"), Th <= Dialogue::PAGE_TALL_TEXT);
				const Dialogue::FPageLayout G = Dialogue::PageLayout(W, DH, Th, Look, Ln.Face);
				TestTrue(LName + TEXT(": the text fits its page box"), G.Text.GetSize().Y >= Th - 0.01f && G.Box.IsInside(G.Text.Min) && G.Box.IsInside(G.Text.Max));
				TestTrue(LName + TEXT(": the page box stays in the lower half"), Inside(G.Box, W, DH) && G.Box.Min.Y >= DH * 0.5f);
			}
		}
	}
	return true;
}

// Greedy word wrap at spaces; a word too long for the line gets a line of its own.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaDialogueWrap, "Bakunawa.Dialogue.Wrap", DialogueFlags)
bool FBakunawaDialogueWrap::RunTest(const FString&)
{
	auto Ten = [](const FString& S) { return 10.0f * S.Len(); };
	const TArray<FString> A = Dialogue::Wrap(TEXT("aa bb cc"), 50.0f, Ten);
	TestEqual(TEXT("two lines"), A.Num(), 2);
	if (A.Num() == 2)
	{
		TestEqual(TEXT("first line"), A[0], FString(TEXT("aa bb")));
		TestEqual(TEXT("second line"), A[1], FString(TEXT("cc")));
	}
	const TArray<FString> B = Dialogue::Wrap(TEXT("aaaaaaaaaa"), 50.0f, Ten);
	TestTrue(TEXT("a long word stays whole"), B.Num() == 1 && B[0] == TEXT("aaaaaaaaaa"));
	TestEqual(TEXT("nothing to wrap"), Dialogue::Wrap(TEXT(""), 50.0f, Ten).Num(), 0);
	const FString Long = TEXT("Nagulat ang ahas at iniluwa ang buwan. Iyan ang buwan natin.");
	const TArray<FString> C = Dialogue::Wrap(Long, 120.0f, Ten);
	TestTrue(TEXT("several lines"), C.Num() > 3);
	for (const FString& L : C)
	{
		TestFalse(TEXT("no leading space"), L.StartsWith(TEXT(" ")));
		TestFalse(TEXT("no trailing space"), L.EndsWith(TEXT(" ")));
		TestTrue(TEXT("fits, or is one word"), Ten(L) <= 120.0f || !L.Contains(TEXT(" ")));
	}
	TestEqual(TEXT("no word lost"), FString::Join(C, TEXT(" ")), Long);
	TestTrue(TEXT("rough width grows with size"), Dialogue::RoughWidth(TEXT("abc"), 20.0f) > Dialogue::RoughWidth(TEXT("abc"), 10.0f));
	TestEqual(TEXT("lines height"), Dialogue::LinesHeight(2, 10.0f, 1, 20.0f), 2 * 10.0f * Dialogue::LINE_H + 6.0f + 20.0f * Dialogue::LINE_H);
	return true;
}

// Final review: under a story page the judge word and the pop count down (they flashed, stale, after the legend); the
// banner waits for the page (the Rise banner shows after it).
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaDialogueTimers, "Bakunawa.Dialogue.Timers", DialogueFlags)
bool FBakunawaDialogueTimers::RunTest(const FString&)
{
	float Judge = 1.2f, Banner = 4.0f, Pop = 1.4f;
	Dialogue::CountDownTimers(Judge, Banner, Pop, 2.0f, true);
	TestEqual(TEXT("the judge word runs out under a page"), Judge, 0.0f);
	TestEqual(TEXT("the pop runs out under a page"), Pop, 0.0f);
	TestEqual(TEXT("the banner waits for the page"), Banner, 4.0f);
	Judge = 1.2f;
	Pop = 1.4f;
	Dialogue::CountDownTimers(Judge, Banner, Pop, 0.5f, false);
	TestTrue(TEXT("no page: all count down"), FMath::IsNearlyEqual(Judge, 0.7f, 1e-4f) && FMath::IsNearlyEqual(Banner, 3.5f, 1e-4f) && FMath::IsNearlyEqual(Pop, 0.9f, 1e-4f));
	Dialogue::CountDownTimers(Judge, Banner, Pop, 10.0f, false);
	TestTrue(TEXT("never below zero"), Judge == 0.0f && Banner == 0.0f && Pop == 0.0f);
	return true;
}

// Lola's lines on screen: the queue plays in order; a page waits to be turned (a headless run turns it after its
// seconds); a corner line shows for its seconds; a line waits for its "not before" time; a page ends a corner line.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaDialogueLinePlayer, "Bakunawa.Dialogue.LinePlayer", DialogueFlags)
bool FBakunawaDialogueLinePlayer::RunTest(const FString&)
{
	const float Dt = 1.0f / 60.0f;
	struct FRun
	{
		Dialogue::FLinePlayer P;
		double Clock = 0.0;
		bool Step(bool bAuto = false) { Clock += 1.0 / 60.0; return P.Tick(1.0f / 60.0f, Clock, bAuto); }
		void RunTo(double T, bool bAuto = false) { while (Clock < T - 1e-9) { Step(bAuto); } }
	};
	const FLine A = { TEXT("a"), TEXT("A"), 3.0f };
	const FLine B = { TEXT("b"), TEXT("B"), 2.5f };
	const FLine Pg = { TEXT("p"), TEXT("P"), 3.0f, ELineKind::Page, ELolaFace::Smile, EStoryPic::Night_Win };
	auto Shows = [](const Dialogue::FLinePlayer& P, const FLine& L) { return FCString::Strcmp(P.Shown.Line.En, L.En) == 0; };
	{
		FRun R;
		R.P.Add(A, R.Clock);
		R.P.Add(B, R.Clock);
		R.RunTo(1.0);
		TestTrue(TEXT("the first corner line shows"), R.P.Shown.bCorner && Shows(R.P, A));
		R.RunTo(3.5);
		TestTrue(TEXT("then the second"), R.P.Shown.bCorner && Shows(R.P, B));
		R.RunTo(6.0);
		TestFalse(TEXT("then nothing"), R.P.Shown.bCorner || R.P.Busy());
	}
	{
		FRun R;
		R.P.Add(Pg, R.Clock);
		R.P.Add(A, R.Clock);
		TestTrue(TEXT("a queued page is left to read"), R.P.PagesLeft());
		R.RunTo(100.0);
		TestTrue(TEXT("a page waits to be turned"), R.P.Shown.bPage && Shows(R.P, Pg));
		TestTrue(TEXT("a page up is left to read"), R.P.PagesLeft());
		TestFalse(TEXT("no corner line over a page"), R.P.SayNow(B));
		R.P.Turn();
		TestFalse(TEXT("turned"), R.P.Shown.bPage);
		TestFalse(TEXT("nothing left to read"), R.P.PagesLeft());
		R.Step();
		TestTrue(TEXT("the next line starts on the next tick"), R.P.Shown.bCorner && Shows(R.P, A));
	}
	{
		FRun R;
		R.P.Add(Pg, R.Clock);
		TestTrue(TEXT("the page opens on the first tick"), R.Step(true));
		const double Opened = R.Clock;
		while (R.P.Shown.bPage && R.Clock < 10.0)
		{
			TestFalse(TEXT("no second opening"), R.Step(true));
		}
		const double Up = R.Clock - Opened;
		TestTrue(FString::Printf(TEXT("a headless run turns a 3 s page after 3 s (%.3f)"), Up), Up >= 3.0 - 1e-6 && Up <= 3.05);
	}
	{
		FRun R;
		FLine Late = Pg;
		Late.NotBefore = 9.0f;
		R.P.Add(Late, R.Clock);
		R.RunTo(8.9);
		TestFalse(TEXT("not before its time"), R.P.Shown.bPage);
		TestTrue(TEXT("but it is left to read"), R.P.PagesLeft());
		R.RunTo(9.05);
		TestTrue(TEXT("at its time"), R.P.Shown.bPage);
	}
	{
		FRun R;
		TestTrue(TEXT("say a corner line now"), R.P.SayNow(A));
		TestFalse(TEXT("not over another"), R.P.SayNow(B));
		R.P.Reset();
		TestTrue(TEXT("a reset leaves the corner line"), R.P.Shown.bCorner);
		R.P.Add(Pg, R.Clock);
		TestTrue(TEXT("the page opens"), R.Step());
		TestTrue(TEXT("over the corner line"), R.P.Shown.bPage && !R.P.Shown.bCorner);
		R.P.Add(Pg, R.Clock);
		R.P.Reset();
		TestFalse(TEXT("a reset closes the page"), R.P.Shown.bPage);
		TestFalse(TEXT("and drops the queue"), R.P.PagesLeft() || R.P.Busy());
	}
	{
		// the legend: six pages, each turned as soon as it opens
		FRun R;
		for (const FLine& L : Story::Lines(EStep::Legend))
		{
			R.P.Add(L, R.Clock);
		}
		TArray<EStoryPic> Seen;
		TArray<bool> Follows;
		int32 Opens = 0;
		for (int32 I = 0; I < 120; ++I)
		{
			if (R.Step())
			{
				Opens += 1;
				Seen.Add(R.P.Shown.Line.Pic);
				Follows.Add(R.P.Shown.bFollows);
				R.P.Turn();
			}
		}
		TestEqual(TEXT("six openings"), Opens, Story::LEGEND_PAGES);
		for (int32 I = 0; I < Seen.Num(); ++I)
		{
			TestEqual(FString::Printf(TEXT("legend page %d in order"), I + 1), Story::LegendPage(Seen[I]), I + 1);
			TestEqual(FString::Printf(TEXT("legend page %d follows the last"), I + 1), Follows[I], I > 0);
		}
	}
	TestTrue(TEXT("1/60 s ticks"), Dt > 0.0f);
	return true;
}

#endif
