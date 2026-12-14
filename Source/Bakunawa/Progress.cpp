#include "Progress.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace Progress
{
	FString SlotFor(const FString& Sim)
	{
		return Sim.IsEmpty() ? FString(SLOT) : FString(SLOT) + TEXT("Sim");
	}

	FString FilePath(const FString& Slot)
	{
		return FPaths::ProjectSavedDir() / TEXT("SaveGames") / (Slot + TEXT(".txt"));
	}

	bool ChapterDone(const FString& Slot)
	{
		FString Text;
		if (!FFileHelper::LoadFileToString(Text, *FilePath(Slot)))
		{
			return false;
		}
		TArray<FString> Lines;
		Text.ParseIntoArrayLines(Lines);
		return Lines.Num() >= 2 && Lines[0].TrimStartAndEnd() == TEXT("Bakunawa progress 1")
			&& Lines.Contains(TEXT("chapter_done=1"));
	}

	void SetChapterDone(bool bDone, const FString& Slot)
	{
		const FString Path = FilePath(Slot);
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path), true);
		FFileHelper::SaveStringToFile(FString::Printf(TEXT("Bakunawa progress 1\nchapter_done=%d\n"), bDone ? 1 : 0), *Path);
	}
}
