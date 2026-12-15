// Chapter 0 (plan docs/superpowers/plans/2026-12-14-chapter-zero-story.md): play modes, the saved unlock, the menu,
// the day's director and Lola's lines.
#include "Misc/AutomationTest.h"
#include "PlayMode.h"
#include "Progress.h"
#include "Menu.h"
#include "Story.h"
#include "HouseKit.h"
#include "Tune.h"
#include "Dressing.h"
#include "Shore.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Materials/MaterialInterface.h"
#include "Engine/Texture2D.h"
#include "UObject/UObjectGlobals.h"

#if WITH_AUTOMATION_TESTS

static constexpr EAutomationTestFlags StoryFlags =
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter;

// Balance runs (-sim good|ok|none) always play the match; the story sim starts the day (or the night on reload); a
// normal launch shows the menu; ?mode= picks the rest, and nonsense falls back to the menu.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaStoryPlayMode, "Bakunawa.Story.PlayMode", StoryFlags)
bool FBakunawaStoryPlayMode::RunTest(const FString&)
{
	struct FCase { const TCHAR* Sim; const TCHAR* Url; EPlayMode Want; };
	const FCase Cases[] = {
		{ TEXT("good"), TEXT(""), EPlayMode::Match }, { TEXT("ok"), TEXT("day"), EPlayMode::Match },
		{ TEXT("none"), TEXT(""), EPlayMode::Match }, { TEXT("story"), TEXT(""), EPlayMode::Day },
		{ TEXT("story"), TEXT("night"), EPlayMode::Night }, { TEXT("menu"), TEXT(""), EPlayMode::Menu },
		{ TEXT("menu"), TEXT("day"), EPlayMode::Day }, { TEXT("menu"), TEXT("match"), EPlayMode::Match },
		{ TEXT(""), TEXT(""), EPlayMode::Menu }, { TEXT(""), TEXT("day"), EPlayMode::Day },
		{ TEXT(""), TEXT("night"), EPlayMode::Night }, { TEXT(""), TEXT("match"), EPlayMode::Match },
		{ TEXT(""), TEXT("bogus"), EPlayMode::Menu },
		// the night-village grill's player styles (2026-12-15)
		{ TEXT("bellonly"), TEXT(""), EPlayMode::Match }, { TEXT("wakeall"), TEXT(""), EPlayMode::Match } };
	for (const FCase& C : Cases)
	{
		TestEqual(FString::Printf(TEXT("sim '%s' url '%s'"), C.Sim, C.Url), int32(PlayMode::Resolve(C.Sim, C.Url)), int32(C.Want));
	}
	for (EPlayMode M : { EPlayMode::Day, EPlayMode::Night, EPlayMode::Match })
	{
		const FString Opt = PlayMode::Option(M);
		TestEqual(FString::Printf(TEXT("option %s round-trips"), *Opt), int32(PlayMode::Resolve(TEXT(""), Opt.RightChop(5))), int32(M));
	}
	return true;
}

// The unlock survives a restart; a missing, corrupt or foreign file reads as "not finished" (and never crashes).
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaStoryProgress, "Bakunawa.Story.Progress", StoryFlags)
bool FBakunawaStoryProgress::RunTest(const FString&)
{
	const FString Slot = TEXT("BakunawaTest");
	const FString File = Progress::FilePath(Slot);
	IFileManager::Get().Delete(*File);
	TestFalse(TEXT("no file: not finished"), Progress::ChapterDone(Slot));
	Progress::SetChapterDone(true, Slot);
	TestTrue(TEXT("saved: finished"), Progress::ChapterDone(Slot));
	Progress::SetChapterDone(false, Slot);
	TestFalse(TEXT("cleared: not finished"), Progress::ChapterDone(Slot));
	// a corrupt file in the slot (junk bytes)
	TArray<uint8> Junk;
	for (int32 I = 0; I < 64; ++I) Junk.Add(uint8(I * 37 + 11));
	TestTrue(TEXT("junk written"), FFileHelper::SaveArrayToFile(Junk, *File));
	TestFalse(TEXT("corrupt save: not finished"), Progress::ChapterDone(Slot));
	TestTrue(TEXT("other text written"), FFileHelper::SaveStringToFile(TEXT("chapter_done=1"), *File));
	TestFalse(TEXT("a file without the header: not finished"), Progress::ChapterDone(Slot));
	IFileManager::Get().Delete(*File);
	return true;
}

// The title menu: the chapter always; Bantay Buwan only once the chapter is done (with a hint while locked); three
// creature cards that never open.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaStoryMenu, "Bakunawa.Story.Menu", StoryFlags)
bool FBakunawaStoryMenu::RunTest(const FString&)
{
	for (bool bDone : { false, true })
	{
		const TArray<Menu::FItem> It = Menu::Items(bDone);
		if (!TestEqual(TEXT("five items"), It.Num(), 5))
		{
			return true;
		}
		TestEqual(TEXT("chapter title"), It[0].Title, FString(TEXT("Kabanata 0 · Ang Ikapitong Buwan")));
		TestTrue(TEXT("chapter always open"), It[0].bEnabled && It[0].Goes == EPlayMode::Day && !It[0].bCard);
		TestEqual(TEXT("match title"), It[1].Title, FString(TEXT("Bantay Buwan")));
		TestEqual(TEXT("match open only when the chapter is done"), It[1].bEnabled, bDone);
		TestTrue(TEXT("match goes to the match"), It[1].Goes == EPlayMode::Match && !It[1].bCard);
		if (!bDone)
		{
			TestEqual(TEXT("locked hint"), It[1].Sub, FString(TEXT("Tapusin muna ang Kabanata 0 · Finish Kabanata 0 first")));
		}
		const TCHAR* Cards[] = { TEXT("Manananggal"), TEXT("Tikbalang"), TEXT("Kapre") };
		for (int32 I = 0; I < 3; ++I)
		{
			TestEqual(TEXT("card title"), It[2 + I].Title, FString(Cards[I]));
			TestTrue(TEXT("card never opens"), It[2 + I].bCard && !It[2 + I].bEnabled);
			TestEqual(TEXT("card sub"), It[2 + I].Sub, FString(TEXT("Malapit na · Coming soon")));
		}
	}
	return true;
}

// Every item is on screen, under the logo, apart from the others, and a click on its middle picks it, at 4:3, 16:9
// and 21:9; the empty sky and the logo pick nothing.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaStoryMenuLayout, "Bakunawa.Story.MenuLayout", StoryFlags)
bool FBakunawaStoryMenuLayout::RunTest(const FString&)
{
	auto Overlap = [](const FBox2D& A, const FBox2D& B)
	{
		return A.Min.X < B.Max.X && B.Min.X < A.Max.X && A.Min.Y < B.Max.Y && B.Min.Y < A.Max.Y;
	};
	const float H = Menu::DESIGN_H;
	TestEqual(TEXT("the HUD's design height"), H, 900.0f);
	for (float W : { H * 4.0f / 3.0f, H * 16.0f / 9.0f, H * 21.0f / 9.0f })
	{
		const FBox2D Logo = Menu::LogoRect(W);
		TestTrue(FString::Printf(TEXT("logo has a size at %.0f"), W), Logo.GetSize().X > 400.0f && Logo.GetSize().Y > 200.0f);
		TestTrue(FString::Printf(TEXT("logo on screen at %.0f"), W), Logo.Min.X >= 0 && Logo.Min.Y >= 0 && Logo.Max.X <= W && Logo.Max.Y <= H);
		TestEqual(FString::Printf(TEXT("logo picks nothing at %.0f"), W), Menu::Hit(Logo.GetCenter(), W), -1);
		TestEqual(FString::Printf(TEXT("corner picks nothing at %.0f"), W), Menu::Hit(FVector2D(5, 5), W), -1);
		for (int32 I = 0; I < 5; ++I)
		{
			const FBox2D R = Menu::Rect(I, W);
			const FString Tag = FString::Printf(TEXT("item %d at %.0f"), I, W);
			TestTrue(Tag + TEXT(" has a size"), R.GetSize().X >= 200.0f && R.GetSize().Y >= 48.0f);
			TestTrue(Tag + TEXT(" on screen"), R.Min.X >= 0 && R.Min.Y >= 0 && R.Max.X <= W && R.Max.Y <= H);
			TestFalse(Tag + TEXT(" clear of the logo"), Overlap(R, Logo));
			TestEqual(Tag + TEXT(" picked by its middle"), Menu::Hit(R.GetCenter(), W), I);
			for (int32 J = I + 1; J < 5; ++J)
			{
				TestFalse(FString::Printf(TEXT("%s apart from item %d"), *Tag, J), Overlap(R, Menu::Rect(J, W)));
			}
		}
	}
	return true;
}

// The day's director: a step ends only once its story pages are read and its own task is done (the cards and the
// legend have no task: they end on their last page; the shadow waits for its 9 s).
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaStoryDirector, "Bakunawa.Story.Director", StoryFlags)
bool FBakunawaStoryDirector::RunTest(const FString&)
{
	auto All = [](EStep S)
	{
		FStoryIn I;
		I.PlayerG = Story::LolaAt(S) + FVector(1.0, 0.0, 1.0);
		I.Pulls = I.GoodHits = I.BellHits = I.Lamps = 99;
		I.bWoke = I.bRelit = I.bPulled = true;
		I.bPagesRead = true;
		return I;
	};
	for (int32 I = 0; I < int32(EStep::Done); ++I)
	{
		const EStep S = EStep(I), Next = EStep(I + 1);
		const FString Name = FString::Printf(TEXT("step %d"), I);
		{
			FStory St;
			St.Step = S;
			FStoryIn Unread = All(S);
			Unread.bPagesRead = false;
			TestFalse(Name + TEXT(" waits for its pages, however long"), St.Tick(100.0f, Unread));
			TestEqual(Name + TEXT(" still there"), int32(St.Step), I);
		}
		FStory St;
		St.Step = S;
		const bool bPagesOnly = S == EStep::MorningCard || S == EStep::AfternoonCard || S == EStep::DuskCard || S == EStep::Legend;
		if (bPagesOnly)
		{
			TestTrue(Name + TEXT(" ends on its last page"), St.Tick(1.0f / 60.0f, All(S)));
		}
		else
		{
			FStoryIn Short = All(S);
			switch (S)
			{
			case EStep::FindLola: case EStep::TakePot: Short.PlayerG = Story::LolaAt(S) + FVector(3.4, 0.0, 0.0); break;
			case EStep::PullBangka: Short.Pulls = Story::PULLS_NEEDED - 1; break;
			case EStep::DrumAlong: Short.GoodHits = Story::HITS_NEEDED - 1; break;
			case EStep::Bell: Short.BellHits = Story::BELL_HITS_NEEDED - 1; break;
			case EStep::Wake: Short.bWoke = false; break;
			case EStep::Torch: Short.bRelit = false; break;
			case EStep::PullCaloy: Short.bPulled = false; break;
			case EStep::Lamps: Short.Lamps = Story::LAMPS_NEEDED - 1; break;
			default: break;
			}
			const float Wait = S == EStep::Shadow ? Story::SHADOW_SECS - 0.2f : 100.0f;
			TestFalse(Name + TEXT(" waits while its own condition is short"), St.Tick(Wait, Short));
			if (S == EStep::Lamps)
			{
				// the last lamp lit: the village glows in the sunset a moment before night falls
				TestFalse(Name + TEXT(" holds on the lit village"), St.Tick(Story::LAMPS_HOLD - 0.2f, All(S)));
				TestTrue(Name + TEXT(" then night falls"), St.Tick(0.3f, All(S)));
			}
			else
			{
				TestTrue(Name + TEXT(" moves on once met"), St.Tick(0.3f, All(S)));
			}
		}
		TestEqual(Name + TEXT(" goes to the next step"), int32(St.Step), I + 1);
		TestEqual(Name + TEXT(" restarts the step clock"), St.StepT, 0.0f);
		if (Next == EStep::Done)
		{
			TestFalse(TEXT("done stays done"), St.Tick(100.0f, All(Next)));
			TestEqual(TEXT("still done"), int32(St.Step), int32(EStep::Done));
		}
	}
	{
		// a lamp short again (cannot happen in the game, but the hold must not carry over): the hold starts again
		FStory St;
		St.Step = EStep::Lamps;
		FStoryIn Short = All(EStep::Lamps);
		Short.Lamps = Story::LAMPS_NEEDED - 1;
		TestFalse(TEXT("lamps: held 2 s"), St.Tick(2.0f, All(EStep::Lamps)));
		TestFalse(TEXT("lamps: one short resets the hold"), St.Tick(0.1f, Short));
		TestFalse(TEXT("lamps: the hold starts over"), St.Tick(Story::LAMPS_HOLD - 0.2f, All(EStep::Lamps)));
	}
	// the fixed waits of a whole day for someone who reads every page and does every task at once: the shadow's
	FStory St;
	float T = 0.0f;
	int32 Moves = 0;
	while (St.Step != EStep::Done && T < 200.0f)
	{
		T += 1.0f / 60.0f;   // the game's ticks: one per step on top of the shadow's seconds
		Moves += St.Tick(1.0f / 60.0f, All(St.Step)) ? 1 : 0;
	}
	TestEqual(TEXT("every step once"), Moves, int32(EStep::Done));
	TestTrue(FString::Printf(TEXT("fixed waits %.1f s <= the shadow's + the lamps' hold + 1 s"), T),
		T <= Story::SHADOW_SECS + Story::LAMPS_HOLD + 1.0f);
	return true;
}

// Lola's lines: every step has some, short enough to read (<= 90 characters each language, 2.5-6 s); every night
// tip exists; the task steps have an objective; the cards have their words; the light and Lola follow the day.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaStoryLines, "Bakunawa.Story.Lines", StoryFlags)
bool FBakunawaStoryLines::RunTest(const FString&)
{
	auto CheckLine = [this](const FLine& L, const FString& Name)
	{
		const bool bText = L.Tl && L.En && FCString::Strlen(L.Tl) > 0 && FCString::Strlen(L.En) > 0;
		TestTrue(Name + TEXT(" has both languages"), bText);
		if (bText)
		{
			TestTrue(Name + TEXT(" short Tagalog"), FCString::Strlen(L.Tl) <= 90);
			TestTrue(Name + TEXT(" short English"), FCString::Strlen(L.En) <= 90);
		}
		TestTrue(Name + TEXT(" readable time"), L.Secs >= 2.5f && L.Secs <= 6.0f);
	};
	for (int32 I = 0; I <= int32(EStep::Done); ++I)
	{
		const EStep S = EStep(I);
		const FString Name = FString::Printf(TEXT("step %d"), I);
		const TArrayView<const FLine> Ls = Story::Lines(S);
		if (S == EStep::Done)
		{
			TestEqual(TEXT("done says nothing"), Ls.Num(), 0);
			continue;
		}
		TestTrue(Name + TEXT(" has lines"), Ls.Num() >= 1);
		for (int32 J = 0; J < Ls.Num(); ++J)
		{
			CheckLine(Ls[J], FString::Printf(TEXT("%s line %d"), *Name, J));
		}
		const bool bTask = S == EStep::FindLola || S == EStep::PullBangka || S == EStep::TakePot || S == EStep::DrumAlong
			|| S == EStep::Bell || S == EStep::Wake || S == EStep::Torch || S == EStep::PullCaloy || S == EStep::Lamps;
		const FString Obj = Story::Objective(S);
		TestEqual(Name + TEXT(" objective only for tasks"), !Obj.IsEmpty(), bTask);
		if (bTask)
		{
			TestTrue(Name + TEXT(" objective in both languages"), Obj.Contains(TEXT(" · ")));
		}
		const bool bCard = S == EStep::MorningCard || S == EStep::AfternoonCard || S == EStep::DuskCard;
		TestEqual(Name + TEXT(" card words only on cards"), Story::CardTl(S) != nullptr && Story::CardEn(S) != nullptr, bCard);
		const DayLook::ETime Want = I <= int32(EStep::Legend) ? DayLook::ETime::Morning
			: I <= int32(EStep::Shadow) ? DayLook::ETime::Afternoon : DayLook::ETime::Dusk;
		TestEqual(Name + TEXT(" light"), int32(Story::Light(S)), int32(Want));
		if (S != EStep::MorningCard && S != EStep::DuskCard)
		{
			const FVector Want2 = I <= int32(EStep::Legend) ? Story::LOLA_SHORE : Story::LOLA_DRUM;
			TestTrue(Name + TEXT(" Lola's place"), Story::LolaAt(S).Equals(Want2));
		}
	}
	for (int32 T = 0; T < int32(ETip::Count); ++T)
	{
		CheckLine(Story::Tip(ETip(T)), FString::Printf(TEXT("tip %d"), T));
	}
	// the places stand clear: Lola, Ana and Ben off the houses, the bangka and Caloy clear of the docks
	for (const FVector& P : { Story::LOLA_SHORE, Story::LOLA_DRUM, Story::ANA_DRUM, Story::BEN_DRUM, Story::BANGKA_TO })
	{
		TestFalse(FString::Printf(TEXT("(%.1f,%.1f) clear of the houses"), P.X, P.Z), HouseKit::InFootprint(P, 0.6f));
	}
	for (float Dx : Tune::DOCK_XS)
	{
		TestTrue(TEXT("bangka clear of the docks"), FMath::Abs(Story::BANGKA_FROM.X - Dx) > 4.0f);
		TestTrue(TEXT("Caloy clear of the docks"), FMath::Abs(Story::CALOY_SEA.X - Dx) > 4.0f);
	}
	// Caloy waits in the water, within a pull's reach of someone standing on the sand's lip
	const float Wl = Shore::Waterline(Story::CALOY_SEA.X), Lip = Shore::LipEdge(Story::CALOY_SEA.X);
	TestTrue(TEXT("Caloy is in the sea"), Story::CALOY_SEA.Z < Wl - 0.8f);
	TestTrue(TEXT("Caloy can be pulled from the shore"), FMath::Abs(Story::CALOY_SEA.Z - Lip) < Tune::PULL_R - 0.6f);
	return true;
}

// The bell lesson replaced the SABAY lesson (2026-12-15): it sits between the drum lesson and waking a house, asks
// for 4 good bell hits, and nothing Lola or the objectives say names SABAY any more.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaStoryBellLesson, "Bakunawa.Story.BellLesson", StoryFlags)
bool FBakunawaStoryBellLesson::RunTest(const FString&)
{
	TestEqual(TEXT("after the drum lesson"), int32(EStep::Bell), int32(EStep::DrumAlong) + 1);
	TestEqual(TEXT("before waking a house"), int32(EStep::Wake), int32(EStep::Bell) + 1);
	TestEqual(TEXT("4 good bell hits"), Story::BELL_HITS_NEEDED, 4);
	const FString Obj = Story::Objective(EStep::Bell);
	TestTrue(TEXT("the objective names the bell"), Obj.Contains(TEXT("kampana")) && Obj.Contains(TEXT("bell")));
	auto NoSabay = [this](const TCHAR* S, const FString& Name)
	{
		// any case: "sabay-sabay" at THE CALL was the phrase the user disliked (final review, 2026-12-15)
		TestFalse(Name + TEXT(" does not say sabay"), FString(S).Contains(TEXT("sabay"), ESearchCase::IgnoreCase));
	};
	for (int32 I = 0; I < int32(EStep::Done); ++I)
	{
		for (const FLine& L : Story::Lines(EStep(I)))
		{
			NoSabay(L.Tl, FString::Printf(TEXT("step %d"), I));
			NoSabay(L.En, FString::Printf(TEXT("step %d"), I));
		}
		NoSabay(Story::Objective(EStep(I)), FString::Printf(TEXT("objective %d"), I));
	}
	for (int32 T = 0; T < int32(ETip::Count); ++T)
	{
		NoSabay(Story::Tip(ETip(T)).Tl, TEXT("tip"));
		NoSabay(Story::Tip(ETip(T)).En, TEXT("tip"));
	}
	return true;
}

// The story's places stay free: no dressing on the bangka's lane or where Lola, Ana and Ben stand, and the lane
// keeps off the villagers' banging rows (z 4.6), the docks and the beach torches.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaStoryPlaces, "Bakunawa.Story.Places", StoryFlags)
bool FBakunawaStoryPlaces::RunTest(const FString&)
{
	const float LaneLo = FMath::Min(Story::BANGKA_FROM.X, Story::BANGKA_TO.X) - Story::BANGKA_HALF_LEN;
	const float LaneHi = FMath::Max(Story::BANGKA_FROM.X, Story::BANGKA_TO.X) + Story::BANGKA_HALF_LEN;
	const float LaneZ = Story::BANGKA_FROM.Z;
	TestTrue(TEXT("the lane runs along the beach"), FMath::IsNearlyEqual(Story::BANGKA_FROM.Z, Story::BANGKA_TO.Z));
	TestTrue(TEXT("the lane is off the banging rows"), LaneZ + Story::BANGKA_HALF_W < 3.6f);
	TestTrue(TEXT("the lane is on the sand"), LaneZ - Story::BANGKA_HALF_W > -0.4f);
	for (float D : Tune::DOCK_XS)
	{
		TestTrue(TEXT("the lane is clear of the docks"), LaneHi < D - 2.4f || LaneLo > D + 2.4f);
	}
	for (const FVector& T : Tune::TORCH_SPOTS)
	{
		const float Dx = FMath::Max(0.0f, FMath::Max(LaneLo - float(T.X), float(T.X) - LaneHi));
		const float Dz = FMath::Max(0.0f, FMath::Abs(float(T.Z) - LaneZ) - Story::BANGKA_HALF_W);
		TestTrue(FString::Printf(TEXT("the lane is clear of the torch at x %.0f"), T.X), FVector2D(Dx, Dz).Size() > 0.6f);
	}
	int32 InLane = 0, OnSpot = 0;
	FString First;
	for (const Dressing::FDressItem& It : Dressing::Layout())
	{
		if (Dressing::IsCarpet(It.Kind))
		{
			continue;   // grass carpet: walked through, drawn under everything
		}
		const float R = 0.3f;
		const bool bLane = It.PosG.X > LaneLo - R && It.PosG.X < LaneHi + R && FMath::Abs(It.PosG.Z - LaneZ) < Story::BANGKA_HALF_W + 0.6f + R;
		bool bSpot = false;
		for (const FVector& P : { Story::LOLA_SHORE, Story::LOLA_DRUM, Story::ANA_DRUM, Story::BEN_DRUM })
		{
			bSpot |= FVector2D(It.PosG.X - P.X, It.PosG.Z - P.Z).Size() < 1.0f + R;
		}
		InLane += bLane ? 1 : 0;
		OnSpot += bSpot ? 1 : 0;
		if ((bLane || bSpot) && First.IsEmpty())
		{
			First = FString::Printf(TEXT("kind %d at (%.1f, %.1f)"), It.Kind, It.PosG.X, It.PosG.Z);
		}
	}
	if (!First.IsEmpty())
	{
		AddError(TEXT("first in the way: ") + First);
	}
	TestEqual(TEXT("dressing on the bangka's lane"), InLane, 0);
	TestEqual(TEXT("dressing on Lola's / Ana's / Ben's spots"), OnSpot, 0);
	return true;
}

// The afternoon's things: the house to wake is the one nearest the drum; the doused torch is a beach torch near it;
// the shadow crosses the whole bay under the clear water, head first, its body trailing.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaStoryAfternoon, "Bakunawa.Story.Afternoon", StoryFlags)
bool FBakunawaStoryAfternoon::RunTest(const FString&)
{
	const int32 Wh = Story::WakeHouse();
	TestTrue(TEXT("a real house"), Wh >= 0 && Wh < 12);
	const float Mine = FlatDist(HouseKit::Place(FMath::Clamp(Wh, 0, 11)).Door, Story::DRUM);
	for (int32 I = 0; I < 12; ++I)
	{
		TestTrue(FString::Printf(TEXT("house %d is no nearer the drum"), I), FlatDist(HouseKit::Place(I).Door, Story::DRUM) >= Mine - 1e-3f);
	}
	TestTrue(TEXT("the house is a short walk from the drum"), Mine < 12.0f);
	const FVector Torch = Tune::TORCH_SPOTS[Story::DAY_TORCH];
	TestTrue(TEXT("the doused torch is on the beach"), Torch.Z < 5.0f);
	TestTrue(TEXT("the doused torch is near the drum"), FlatDist(Torch, Story::DRUM) < 14.0f);

	const FVector Start = Story::ShadowSeg(0.0f, 0), End = Story::ShadowSeg(Story::SHADOW_SECS, 0);
	TestTrue(TEXT("the head starts at the bay's west end"), FMath::IsNearlyEqual(Start.X, -80.0, 0.5));
	TestTrue(TEXT("the head ends at the bay's east end"), FMath::IsNearlyEqual(End.X, 80.0, 0.5));
	for (float T = 0.0f; T <= Story::SHADOW_SECS; T += 0.5f)
	{
		FVector Prev = Story::ShadowSeg(T, 0);
		for (int32 I = 0; I < Story::SHADOW_SEGS; ++I)
		{
			const FVector P = Story::ShadowSeg(T, I);
			const FString Tag = FString::Printf(TEXT("t %.1f seg %d"), T, I);
			TestTrue(Tag + TEXT(" under the water"), P.Y <= Tune::SEA_Y - 1.8f);
			TestTrue(Tag + TEXT(" in the bay in front of the village"), P.Z > -20.0f && P.Z < -8.0f);
			if (I > 0)
			{
				TestTrue(Tag + TEXT(" trails behind"), P.X < Prev.X);
				const double Gap = FVector::Dist(P, Prev);
				TestTrue(Tag + TEXT(" keeps the body together"), Gap > 0.8 && Gap < 3.0);
			}
			Prev = P;
		}
	}
	return true;
}

// The sunset task (2026-12-15 fix list: "the sunset i cant see that ... add time or something task or quest so that
// we can play the sunset lights"): after the dusk card you light LAMPS_NEEDED door lanterns near the drum on the beat,
// in the sunset light, which deepens a little with each lamp; then night falls.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaStoryLamps, "Bakunawa.Story.Lamps", StoryFlags)
bool FBakunawaStoryLamps::RunTest(const FString&)
{
	TestEqual(TEXT("the lamps come after the dusk card"), int32(EStep::Lamps), int32(EStep::DuskCard) + 1);
	TestEqual(TEXT("and are the day's last task"), int32(EStep::Done), int32(EStep::Lamps) + 1);
	TestEqual(TEXT("in the sunset light"), int32(Story::Light(EStep::Lamps)), int32(DayLook::ETime::Dusk));
	TestTrue(TEXT("Lola waits at the drum"), Story::LolaAt(EStep::Lamps).Equals(Story::LOLA_DRUM));

	const TArray<int32> Lamps = Story::LampHouses();
	TestEqual(TEXT("one house per lamp"), Lamps.Num(), Story::LAMPS_NEEDED);
	const int32 Wh = Story::WakeHouse();
	float Far = 0.0f;
	for (int32 I = 0; I < Lamps.Num(); ++I)
	{
		const int32 H = Lamps[I];
		const FString Tag = FString::Printf(TEXT("lamp %d (house %d)"), I, H);
		TestTrue(Tag + TEXT(" is a real house"), H >= 0 && H < int32(UE_ARRAY_COUNT(Tune::HOUSE_SPOTS)));
		TestNotEqual(Tag + TEXT(" is not the woken house (its lantern is lit already)"), H, Wh);
		const FVector P = HouseKit::LanternAt(H);
		Far = FMath::Max(Far, FlatDist(P, Story::DRUM));
		TestTrue(Tag + TEXT(" a short walk from the drum"), FlatDist(P, Story::DRUM) < 24.0f);
		TestFalse(Tag + TEXT(" stands clear of its house"), HouseKit::InFootprint(P, 0.2f));
		TestFalse(Tag + TEXT(" can be reached from the street side"), HouseKit::InFootprint(P + FVector(0, 0, -1.0), 0.3f));
		TestTrue(Tag + TEXT(" out of the bell's reach"), FlatDist(P, Tune::BELL_POS) > Story::LAMP_R + Tune::BELL_REACH);
		for (int32 J = 0; J < I; ++J)
		{
			TestNotEqual(Tag + TEXT(" not twice"), H, Lamps[J]);
			TestTrue(Tag + TEXT(" its reach apart from the others"), FlatDist(P, HouseKit::LanternAt(Lamps[J])) > 2.0f * Story::LAMP_R);
		}
	}
	for (int32 H = 0; H < int32(UE_ARRAY_COUNT(Tune::HOUSE_SPOTS)); ++H)
	{
		if (H != Wh && !Lamps.Contains(H))
		{
			TestTrue(FString::Printf(TEXT("house %d's lantern is no nearer the drum"), H), FlatDist(HouseKit::LanternAt(H), Story::DRUM) >= Far - 1e-3f);
		}
	}
	// the lantern is the one BuildHouses puts by the door: beside it, in front of the house
	for (int32 H = 0; H < int32(UE_ARRAY_COUNT(Tune::HOUSE_SPOTS)); ++H)
	{
		const HouseKit::FPlaced P = HouseKit::Place(H);
		const FVector L = HouseKit::LanternAt(H);
		TestTrue(FString::Printf(TEXT("house %d's lantern by its door"), H), FlatDist(L, P.Door) < 2.5f);
		TestTrue(FString::Printf(TEXT("house %d's lantern in front"), H), L.Z < P.Centre.Z - P.Half.Y);
	}

	// the sunset deepens with each lamp, but stays a sunset
	TestEqual(TEXT("no lamp: the dusk as it is"), Story::SunsetK(0), 0.0f);
	for (int32 N = 1; N <= Story::LAMPS_NEEDED; ++N)
	{
		TestTrue(FString::Printf(TEXT("lamp %d deepens it"), N), Story::SunsetK(N) > Story::SunsetK(N - 1));
	}
	TestTrue(TEXT("all lit: still a sunset"), Story::SunsetK(Story::LAMPS_NEEDED) > 0.3f && Story::SunsetK(Story::LAMPS_NEEDED) <= 0.5f);
	TestEqual(TEXT("past the last lamp: no further"), Story::SunsetK(Story::LAMPS_NEEDED + 3), Story::SunsetK(Story::LAMPS_NEEDED));

	// Lola's cheer when the last lamp lights shows through the hold
	const FLine Lit = Story::LampsLitLine();
	TestTrue(TEXT("the cheer in both languages"), Lit.Tl && Lit.En && FCString::Strlen(Lit.Tl) > 0 && FCString::Strlen(Lit.En) > 0);
	TestEqual(TEXT("the cheer is a corner line"), int32(Lit.Kind), int32(ELineKind::Corner));
	TestEqual(TEXT("Lola is glad"), int32(Lit.Face), int32(ELolaFace::Joy));
	TestTrue(TEXT("the cheer fits the hold"), Lit.Secs >= 2.5f && Lit.Secs <= Story::LAMPS_HOLD);
	return true;
}

// The night: each tip once; the win's tilt and spots run 0 -> 1 in order; a sim never writes the player's save;
// the moon material has the spots, off by default (the match looks the same).
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaStoryNight, "Bakunawa.Story.Night", StoryFlags)
bool FBakunawaStoryNight::RunTest(const FString&)
{
	Story::FTips Tips;
	TestTrue(TEXT("the first slam is told"), Tips.First(ETip::Slam));
	TestFalse(TEXT("the second slam is not"), Tips.First(ETip::Slam));
	TestTrue(TEXT("the first roar is told"), Tips.First(ETip::Roar));
	TestTrue(TEXT("the first rise is told"), Tips.First(ETip::Rise));
	TestTrue(TEXT("the call is told"), Tips.First(ETip::Call));
	TestFalse(TEXT("the call is told once"), Tips.First(ETip::Call));

	TestEqual(TEXT("tilt starts level"), Story::TiltAt(0.0f), 0.0f);
	TestEqual(TEXT("tilt ends up"), Story::TiltAt(Story::TILT_SECS), 1.0f);
	TestEqual(TEXT("tilt stays up"), Story::TiltAt(30.0f), 1.0f);
	TestEqual(TEXT("no spots at the spit"), Story::SpotsAt(0.0f), 0.0f);
	TestEqual(TEXT("no spots before they start"), Story::SpotsAt(Story::SPOTS_FROM), 0.0f);
	TestEqual(TEXT("all spots after"), Story::SpotsAt(Story::SPOTS_FROM + Story::SPOTS_SECS), 1.0f);
	float PrevT = 0.0f, PrevS = 0.0f;
	for (float T = 0.0f; T < 10.0f; T += 0.1f)
	{
		TestTrue(TEXT("tilt never goes back"), Story::TiltAt(T) >= PrevT - 1e-5f);
		TestTrue(TEXT("spots never fade back"), Story::SpotsAt(T) >= PrevS - 1e-5f);
		PrevT = Story::TiltAt(T);
		PrevS = Story::SpotsAt(T);
	}

	const float Card = Story::UNLOCK_CARD_SECS;
	TestTrue(TEXT("the unlock card stays up a long time"), Card >= 600.0f);
	TestTrue(TEXT("a 240 fps frame still counts the unlock card down"), Card - 1.0f / 240.0f < Card);

	TestEqual(TEXT("a game writes the player's save"), Progress::SlotFor(TEXT("")), FString(Progress::SLOT));
	TestNotEqual(TEXT("a sim writes its own"), Progress::SlotFor(TEXT("story")), FString(Progress::SLOT));
	TestFalse(TEXT("the sim slot is a usable name"), Progress::SlotFor(TEXT("story")).Contains(TEXT(" ")));

	UMaterialInterface* Moon = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Bakunawa/Materials/M_Moon.M_Moon"));
	TestNotNull(TEXT("the moon material"), Moon);
	if (Moon)
	{
		float Spots = -1.0f;
		TestTrue(TEXT("the moon has spots"), Moon->GetScalarParameterDefaultValue(FHashedMaterialParameterInfo(TEXT("Spots")), Spots));
		TestEqual(TEXT("off by default"), Spots, 0.0f);
	}
	return true;
}

// The story sim: three nights at most, and one result line.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaStorySim, "Bakunawa.Story.Sim", StoryFlags)
bool FBakunawaStorySim::RunTest(const FString&)
{
	TestTrue(TEXT("one lost night: try again"), Story::RetryNight(1));
	TestTrue(TEXT("two lost nights: try again"), Story::RetryNight(2));
	TestFalse(TEXT("three lost nights: give up"), Story::RetryNight(Story::MAX_NIGHTS));
	TestEqual(TEXT("done"), Story::SimResult(true, 99.6f, 1), FString(TEXT("CHAPTER DONE day=1:39 nights=1")));
	TestEqual(TEXT("failed"), Story::SimResult(false, 70.0f, 3), FString(TEXT("CHAPTER FAILED day=1:10 nights=3")));
	TestEqual(TEXT("a short day"), Story::SimResult(true, 9.0f, 2), FString(TEXT("CHAPTER DONE day=0:09 nights=2")));
	return true;
}

// Final review: (the beat clicks that must never turn the legend's pages are Bakunawa.Dialogue.PageTurn's now);
// Lola's win line points at the bamboo on the moon (the user's bamboo-moon ending).
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaStoryReviewFixes, "Bakunawa.Story.ReviewFixes", StoryFlags)
bool FBakunawaStoryReviewFixes::RunTest(const FString&)
{
	bool bBambooTl = false, bBambooEn = false;
	for (ETip T : { ETip::Win1, ETip::Win2, ETip::Win3 })
	{
		bBambooTl |= FString(Story::Tip(T).Tl).Contains(TEXT("kawayan"));
		bBambooEn |= FString(Story::Tip(T).En).Contains(TEXT("bamboo"));
	}
	TestTrue(TEXT("Lola names the bamboo (Tagalog)"), bBambooTl);
	TestTrue(TEXT("Lola names the bamboo (English)"), bBambooEn);
	return true;
}

// The storybook dialogue (spec 2026-12-15-story-dialogue-design.md section 1): every line says whether it is a story
// page or a corner line, which of Lola's 6 faces shows with it, and which picture a page uses.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaStoryLineKinds, "Bakunawa.Story.LineKinds", StoryFlags)
bool FBakunawaStoryLineKinds::RunTest(const FString&)
{
	using K = ELineKind;
	using F = ELolaFace;
	using P = EStoryPic;
	struct FWant { EStep S; int32 I; K Kind; F Face; P Pic; float NotBefore; };
	const FWant Want[] = {
		{ EStep::MorningCard, 0, K::Page, F::None, P::Card_Umaga, 0.0f },
		{ EStep::FindLola, 0, K::Corner, F::Smile, P::None, 0.0f },
		{ EStep::PullBangka, 0, K::Page, F::Determined, P::Beat_PullBangka, 0.0f },
		{ EStep::PullBangka, 1, K::Page, F::Determined, P::Beat_PullBangka, 0.0f },
		{ EStep::PullBangka, 2, K::Page, F::Determined, P::Beat_PullBangka, 0.0f },
		{ EStep::Legend, 0, K::Page, F::Legend, P::Legend_1_SevenMoons, 0.0f },
		{ EStep::Legend, 1, K::Page, F::Legend, P::Legend_2_Rises, 0.0f },
		{ EStep::Legend, 2, K::Page, F::Legend, P::Legend_3_Swallows, 0.0f },
		{ EStep::Legend, 3, K::Page, F::Legend, P::Legend_4_Noise, 0.0f },
		{ EStep::Legend, 4, K::Page, F::Legend, P::Legend_5_Together, 0.0f },
		{ EStep::Legend, 5, K::Page, F::Legend, P::Legend_6_SpatOut, 0.0f },
		{ EStep::AfternoonCard, 0, K::Page, F::None, P::Card_Hapon, 0.0f },
		{ EStep::TakePot, 0, K::Corner, F::Determined, P::None, 0.0f },
		{ EStep::TakePot, 1, K::Corner, F::Determined, P::None, 0.0f },
		{ EStep::DrumAlong, 0, K::Corner, F::Smile, P::None, 0.0f },
		{ EStep::DrumAlong, 1, K::Corner, F::Smile, P::None, 0.0f },
		{ EStep::Bell, 0, K::Corner, F::Smile, P::None, 0.0f },
		{ EStep::Bell, 1, K::Corner, F::Smile, P::None, 0.0f },
		{ EStep::Wake, 0, K::Corner, F::Smile, P::None, 0.0f },
		{ EStep::Wake, 1, K::Corner, F::Smile, P::None, 0.0f },
		{ EStep::Torch, 0, K::Corner, F::Alarmed, P::None, 0.0f },
		{ EStep::Torch, 1, K::Corner, F::Alarmed, P::None, 0.0f },
		{ EStep::PullCaloy, 0, K::Page, F::Alarmed, P::Beat_Caloy, 0.0f },
		{ EStep::PullCaloy, 1, K::Page, F::Alarmed, P::Beat_Caloy, 0.0f },
		{ EStep::Shadow, 0, K::Corner, F::Alarmed, P::None, 0.0f },
		{ EStep::Shadow, 1, K::Page, F::Alarmed, P::Beat_Shadow, Story::SHADOW_SECS },
		{ EStep::Shadow, 2, K::Page, F::Determined, P::Beat_Shadow, Story::SHADOW_SECS },
		{ EStep::DuskCard, 0, K::Page, F::None, P::Card_Takipsilim, 0.0f },
		{ EStep::Lamps, 0, K::Corner, F::Determined, P::None, 0.0f },
		{ EStep::Lamps, 1, K::Corner, F::Smile, P::None, 0.0f },
	};
	auto Same = [this](const FLine& L, K Kind, F Face, P Pic, float NotBefore, const FString& Name)
	{
		TestEqual(Name + TEXT(" kind"), int32(L.Kind), int32(Kind));
		TestEqual(Name + TEXT(" face"), int32(L.Face), int32(Face));
		TestEqual(Name + TEXT(" picture"), int32(L.Pic), int32(Pic));
		TestEqual(Name + TEXT(" not before"), L.NotBefore, NotBefore);
	};
	TArray<FLine> All;
	int32 Rows = 0;
	for (int32 S = 0; S < int32(EStep::Done); ++S)
	{
		const TArrayView<const FLine> Ls = Story::Lines(EStep(S));
		for (int32 I = 0; I < Ls.Num(); ++I)
		{
			All.Add(Ls[I]);
			const FString Name = FString::Printf(TEXT("step %d line %d"), S, I);
			int32 Found = 0;
			for (const FWant& W : Want)
			{
				if (int32(W.S) == S && W.I == I)
				{
					Found += 1;
					Same(Ls[I], W.Kind, W.Face, W.Pic, W.NotBefore, Name);
				}
			}
			TestEqual(Name + TEXT(" has one row in the table"), Found, 1);
			Rows += Found;
		}
	}
	TestEqual(TEXT("every row is a line"), Rows, int32(UE_ARRAY_COUNT(Want)));

	Same(Story::Tip(ETip::Rise), K::Page, F::Alarmed, P::Night_Eclipse, 0.0f, TEXT("tip rise"));
	Same(Story::Tip(ETip::Slam), K::Corner, F::Alarmed, P::None, 0.0f, TEXT("tip slam"));
	Same(Story::Tip(ETip::Tongue), K::Corner, F::Alarmed, P::None, 0.0f, TEXT("tip tongue"));
	Same(Story::Tip(ETip::Roar), K::Corner, F::Determined, P::None, 0.0f, TEXT("tip roar"));
	Same(Story::Tip(ETip::Call), K::Corner, F::Determined, P::None, 0.0f, TEXT("tip call"));
	Same(Story::Tip(ETip::Lost), K::Page, F::Sad, P::Night_Lose, 0.0f, TEXT("tip lost"));
	Same(Story::Tip(ETip::Win1), K::Corner, F::Joy, P::None, 0.0f, TEXT("tip win1"));
	Same(Story::Tip(ETip::Win2), K::Page, F::Legend, P::Night_Win, Story::WIN_PAGES_AT, TEXT("tip win2"));
	Same(Story::Tip(ETip::Win3), K::Page, F::Smile, P::Night_Win, Story::WIN_PAGES_AT, TEXT("tip win3"));
	Same(Story::Tip(ETip::Hurt), K::Corner, F::Alarmed, P::None, 0.0f, TEXT("tip hurt"));
	Same(Story::Tip(ETip::Healed), K::Corner, F::Smile, P::None, 0.0f, TEXT("tip healed"));
	Same(Story::Tip(ETip::GoBell), K::Corner, F::Determined, P::None, 0.0f, TEXT("tip go to the bell"));
	TestTrue(TEXT("the bell tip names the bell"), FString(Story::Tip(ETip::GoBell).Tl).Contains(TEXT("kampana")) && FString(Story::Tip(ETip::GoBell).En).Contains(TEXT("bell")));
	TestTrue(TEXT("the hurt tip says help on the beat"), FString(Story::Tip(ETip::Hurt).En).Contains(TEXT("beat")));
	TestEqual(TEXT("the win pages wait for the moon's spots"), Story::WIN_PAGES_AT, Story::SPOTS_FROM + Story::SPOTS_SECS);
	for (int32 T = 0; T < int32(ETip::Count); ++T)
	{
		All.Add(Story::Tip(ETip(T)));
	}
	All.Add(Story::MissLine());
	int32 Narrators = 0;
	for (int32 I = 0; I < All.Num(); ++I)
	{
		const FLine& L = All[I];
		const FString Name = FString::Printf(TEXT("line %d (%s)"), I, L.En);
		TestEqual(Name + TEXT(": a page has a picture, a corner line none"), L.Kind == K::Page, L.Pic != P::None);
		TestTrue(Name + TEXT(": a corner line never waits"), L.Kind == K::Page || L.NotBefore == 0.0f);
		Narrators += L.Face == F::None ? 1 : 0;
		if (L.Face == F::None)
		{
			TestTrue(Name + TEXT(": only the cards are the narrator's"), L.Pic == P::Card_Umaga || L.Pic == P::Card_Hapon || L.Pic == P::Card_Takipsilim);
		}
	}
	TestEqual(TEXT("three narrator pages"), Narrators, 3);

	const FLine First = Story::NightLine(ETip::Rise, 0);
	TestEqual(TEXT("the first night's rise is a page"), int32(First.Kind), int32(K::Page));
	const FLine Again = Story::NightLine(ETip::Rise, 1);
	TestEqual(TEXT("a retried night's rise is a corner line"), int32(Again.Kind), int32(K::Corner));
	TestEqual(TEXT("... with no picture"), int32(Again.Pic), int32(P::None));
	TestEqual(TEXT("... and Lola alarmed"), int32(Again.Face), int32(F::Alarmed));
	TestTrue(TEXT("... saying the same words"), Again.Tl == Story::Tip(ETip::Rise).Tl && Again.En == Story::Tip(ETip::Rise).En);
	const FLine Slam = Story::NightLine(ETip::Slam, 0), SlamTip = Story::Tip(ETip::Slam);
	TestTrue(TEXT("other tips are unchanged"), Slam.Tl == SlamTip.Tl && Slam.En == SlamTip.En && Slam.Secs == SlamTip.Secs
		&& Slam.Kind == SlamTip.Kind && Slam.Face == SlamTip.Face && Slam.Pic == SlamTip.Pic && Slam.NotBefore == SlamTip.NotBefore);
	const FLine Miss = Story::MissLine();
	TestEqual(TEXT("the miss line is a corner line"), int32(Miss.Kind), int32(K::Corner));
	TestEqual(TEXT("... with Lola smiling"), int32(Miss.Face), int32(F::Smile));
	TestTrue(TEXT("... on the beat"), FString(Miss.Tl).StartsWith(TEXT("Sa kumpas")));

	// every picture and face is an asset under /Game/Bakunawa/UI/Story, imported from StoryArt/<Name>.png
	TSet<FString> Names;
	auto CheckAsset = [this, &Names](const FString& Name, const FString& Path, const FString& What)
	{
		TestFalse(What + TEXT(" has a name"), Name.IsEmpty());
		TestEqual(What + TEXT(" path"), Path, FString(TEXT("/Game/Bakunawa/UI/Story/T_Story_")) + Name + TEXT(".T_Story_") + Name);
		TestTrue(What + TEXT(" source file ") + Name, FPaths::FileExists(FPaths::ProjectDir() / TEXT("StoryArt") / Name + TEXT(".png")));
		bool bDup = false;
		Names.Add(Name, &bDup);
		TestFalse(What + TEXT(" unique"), bDup);
	};
	for (int32 I = 1; I < int32(P::Count); ++I)
	{
		CheckAsset(Story::PicName(P(I)), Story::PicPath(P(I)), FString::Printf(TEXT("picture %d"), I));
	}
	for (int32 I = 1; I < int32(F::Count); ++I)
	{
		CheckAsset(Story::FaceName(F(I)), Story::FacePath(F(I)), FString::Printf(TEXT("face %d"), I));
	}
	TestEqual(TEXT("21 pictures"), Names.Num(), 21);
	TestTrue(TEXT("no picture: no path"), Story::PicPath(P::None).IsEmpty() && Story::FacePath(F::None).IsEmpty());

	TestEqual(TEXT("legend page 3"), Story::LegendPage(P::Legend_3_Swallows), 3);
	TestEqual(TEXT("legend page 6"), Story::LegendPage(P::Legend_6_SpatOut), Story::LEGEND_PAGES);
	TestEqual(TEXT("not a legend page"), Story::LegendPage(P::Night_Win), 0);
	TestEqual(TEXT("the afternoon card"), int32(Story::CardStep(P::Card_Hapon)), int32(EStep::AfternoonCard));
	TestEqual(TEXT("the morning card"), int32(Story::CardStep(P::Card_Umaga)), int32(EStep::MorningCard));
	TestEqual(TEXT("the dusk card"), int32(Story::CardStep(P::Card_Takipsilim)), int32(EStep::DuskCard));
	TestEqual(TEXT("not a card"), int32(Story::CardStep(P::Beat_Caloy)), int32(EStep::Done));

	Story::FTips Ts;
	TestFalse(TEXT("nothing told yet"), Ts.Told(ETip::Rise));
	TestFalse(TEXT("asking does not tell"), Ts.Told(ETip::Rise));
	TestTrue(TEXT("first rise"), Ts.First(ETip::Rise));
	TestTrue(TEXT("told after"), Ts.Told(ETip::Rise));
	TestFalse(TEXT("only what was told"), Ts.Told(ETip::Slam));

	TestEqual(TEXT("R after the rise counts a night"), Story::NightsForRetry(0, true), 1);
	TestEqual(TEXT("R before the rise does not"), Story::NightsForRetry(0, false), 0);
	TestEqual(TEXT("R on the third night"), Story::NightsForRetry(2, true), 3);
	TestEqual(TEXT("retry options"), Story::RetryOptions(70.0f, 1), FString(TEXT("day=70.0?nights=1")));
	return true;
}

// The story pictures are game textures (Tools/make_assets.py step "storyart"): UI group, no mips, never streamed,
// sRGB; the scenes 1536x1024, Lola's portraits 1024x1536.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaStoryPictures, "Bakunawa.Story.Pictures", StoryFlags)
bool FBakunawaStoryPictures::RunTest(const FString&)
{
	auto Check = [this](const FString& Path, int32 Wx, int32 Hy)
	{
		UTexture2D* Tex = LoadObject<UTexture2D>(nullptr, *Path);
		TestNotNull(Path + TEXT(" loads"), Tex);
		if (!Tex)
		{
			return;
		}
		TestEqual(Path + TEXT(" UI group"), int32(Tex->LODGroup), int32(TEXTUREGROUP_UI));
		TestTrue(Path + TEXT(" never streamed"), Tex->NeverStream);
		TestTrue(Path + TEXT(" sRGB"), Tex->SRGB);
#if WITH_EDITORONLY_DATA
		TestEqual(Path + TEXT(" no mips"), int32(Tex->MipGenSettings), int32(TMGS_NoMipmaps));
		TestEqual(Path + TEXT(" width"), int32(Tex->Source.GetSizeX()), Wx);
		TestEqual(Path + TEXT(" height"), int32(Tex->Source.GetSizeY()), Hy);
#endif
	};
	for (int32 I = 1; I < int32(EStoryPic::Count); ++I)
	{
		Check(Story::PicPath(EStoryPic(I)), 1536, 1024);
	}
	for (int32 I = 1; I < int32(ELolaFace::Count); ++I)
	{
		Check(Story::FacePath(ELolaFace(I)), 1024, 1536);
	}
	return true;
}

#endif
