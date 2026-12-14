// Chapter 0 (plan docs/superpowers/plans/2026-12-14-chapter-zero-story.md): play modes, the saved unlock, the menu,
// the day's director and Lola's lines.
#include "Misc/AutomationTest.h"
#include "PlayMode.h"
#include "Progress.h"
#include "Menu.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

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
		{ TEXT(""), TEXT("bogus"), EPlayMode::Menu } };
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

#endif
