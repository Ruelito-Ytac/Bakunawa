// The player's settings in the game (UI pass Task 9): loaded at start, saved when the timing offset changes.
#include "BakunawaGame.h"
#include "AudioDevice.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Progress.h"

void ABakunawaGame::LoadPrefs()
{
	Prefs = Settings::Load(Progress::SlotFor(Sim));
	FString Style;
	if (FParse::Value(FCommandLine::Get(), TEXT("-LaneStyle="), Style))
	{
		UiKit::LaneStyleFrom(Style, Prefs.Lane);   // shots of each lane style
	}
	UserOffsetMs = float(Prefs.OffsetMs);
	ApplyVolume();
}

void ABakunawaGame::SavePrefs()
{
	Prefs.OffsetMs = FMath::Clamp(FMath::RoundToInt(UserOffsetMs / 10.0f) * 10, -Settings::OFFSET_MAX_MS, Settings::OFFSET_MAX_MS);
	UserOffsetMs = float(Prefs.OffsetMs);
	Settings::Save(Prefs, Progress::SlotFor(Sim));
}

void ABakunawaGame::ApplyVolume()
{
	if (UWorld* W = GetWorld())
	{
		if (FAudioDeviceHandle D = W->GetAudioDevice())
		{
			D->SetTransientPrimaryVolume(Prefs.VolumePct / 100.0f);
		}
	}
}
