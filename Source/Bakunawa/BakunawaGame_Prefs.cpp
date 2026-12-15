// The player's settings in the game (UI pass Task 9): loaded at start, saved when the timing offset changes.
#include "BakunawaGame.h"
#include "AudioDevice.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Progress.h"
#include "HAL/PlatformTime.h"
#include "Tune.h"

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

void ABakunawaGame::SetPaused(bool bPause)
{
	if (bPaused != bPause)
	{
		bPaused = bPause;
		UE_LOG(LogBakunawa, Display, TEXT("pause %d at t=%.1f"), bPause ? 1 : 0, Clock);
	}
}

bool ABakunawaGame::ShouldHold(EPlayMode M, bool bPageUp, bool bPause)
{
	return bPause || (M == EPlayMode::Night && bPageUp);
}

double ABakunawaGame::StepClock(double C, float Dt, bool bHold)
{
	return bHold ? C : C + Dt;
}

void ABakunawaGame::TickTapTest(bool bOn, const TArray<double>& Presses, TArray<int32>& OutMs)
{
	if (!bOn)
	{
		TapStart = -1.0;
		return;
	}
	const double Now = FPlatformTime::Seconds();
	const double Period = 60.0 / Tune::BPM;
	if (TapStart < 0.0)
	{
		TapStart = Now + 0.4;
		TapNext = 0;
	}
	while (Now >= TapStart + TapNext * Period)
	{
		Play2D(SDrum);   // heard about the audio latency later
		++TapNext;
	}
	const double Shift = InputShift();
	for (const double Press : Presses)
	{
		const double T = Press - Shift - TapStart;
		const int32 N = FMath::RoundToInt(T / Period);
		if (N < 0 || N >= TapNext + 1)
		{
			continue;
		}
		OutMs.Add(FMath::RoundToInt((T - N * Period) * 1000.0));
		if (OutMs.Num() > 6)
		{
			OutMs.RemoveAt(0);
		}
	}
}
