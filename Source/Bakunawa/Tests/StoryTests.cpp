// Chapter 0 (plan docs/superpowers/plans/2026-12-14-chapter-zero-story.md): play modes, the saved unlock, the menu,
// the day's director and Lola's lines.
#include "Misc/AutomationTest.h"
#include "PlayMode.h"
#include "Progress.h"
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

#endif
