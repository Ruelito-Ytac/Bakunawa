#include "Settings.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace Settings
{
	namespace
	{
		bool ReadInt(const FString& V, int32& Out)
		{
			const FString T = V.TrimStartAndEnd();
			if (T.IsEmpty() || !(T.IsNumeric()))
			{
				return false;
			}
			Out = FCString::Atoi(*T);
			return true;
		}
	}

	const TCHAR* PromptsName(EPrompts P)
	{
		switch (P)
		{
		case EPrompts::Keyboard: return TEXT("keyboard");
		case EPrompts::Controller: return TEXT("controller");
		default: return TEXT("auto");
		}
	}

	FSettings Parse(const FString& Text)
	{
		FSettings S;
		FString Body = Text;
		if (Body.Len() > 0 && Body[0] == TCHAR(0xFEFF))
		{
			Body.RightChopInline(1);   // a BOM that came through as a character
		}
		TArray<FString> Lines;
		Body.ParseIntoArrayLines(Lines);
		for (FString Line : Lines)
		{
			Line.RemoveFromStart(TEXT("\xEF\xBB\xBF"));   // a BOM read as three Latin-1 characters
			FString Key, Value;
			if (!Line.Split(TEXT("="), &Key, &Value))
			{
				continue;
			}
			Key = Key.TrimStartAndEnd().ToLower();
			Value = Value.TrimStartAndEnd();
			int32 N = 0;
			if (Key == TEXT("lane"))
			{
				UiKit::LaneStyleFrom(Value, S.Lane);
			}
			else if (Key == TEXT("prompts"))
			{
				for (EPrompts P : { EPrompts::Auto, EPrompts::Keyboard, EPrompts::Controller })
				{
					if (Value.Equals(PromptsName(P), ESearchCase::IgnoreCase))
					{
						S.Prompts = P;
					}
				}
			}
			else if (Key == TEXT("offset_ms") && ReadInt(Value, N))
			{
				S.OffsetMs = FMath::Clamp(FMath::RoundToInt(N / 10.0f) * 10, -OFFSET_MAX_MS, OFFSET_MAX_MS);
			}
			else if (Key == TEXT("volume") && ReadInt(Value, N))
			{
				S.VolumePct = FMath::Clamp(N, 0, 100);
			}
		}
		return S;
	}

	FString Format(const FSettings& S)
	{
		return FString::Printf(TEXT("Bakunawa settings 1\nlane=%s\nprompts=%s\noffset_ms=%d\nvolume=%d\n"),
			UiKit::LaneStyleName(S.Lane), PromptsName(S.Prompts), S.OffsetMs, S.VolumePct);
	}

	FString FilePath(const FString& Slot)
	{
		return FPaths::ProjectSavedDir() / TEXT("SaveGames") / (Slot + TEXT("_Settings.txt"));
	}

	FSettings Load(const FString& Slot)
	{
		FString Text;
		return FFileHelper::LoadFileToString(Text, *FilePath(Slot)) ? Parse(Text) : FSettings();
	}

	void Save(const FSettings& S, const FString& Slot)
	{
		const FString Path = FilePath(Slot);
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path), true);
		FFileHelper::SaveStringToFile(Format(S), *Path, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	}
}
