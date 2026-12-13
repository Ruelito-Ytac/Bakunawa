// The drum's beat grid and hit judging (main.gd: beat_time / _set_bpm / kid_hit).
#pragma once

#include "CoreMinimal.h"
#include "Tune.h"

struct FBeatClock
{
	double Period = 60.0 / Tune::BPM;
	double AnchorT = Tune::FIRST_BEAT_T;
	int32 AnchorN = 0;
	int32 NextN = 0;   // the next beat that has not sounded yet

	double BeatTime(int32 N) const { return AnchorT + double(N - AnchorN) * Period; }

	/** The beat whose time is closest to T. */
	int32 NearestBeat(double T) const { return int32(FMath::RoundHalfFromZero((T - AnchorT) / Period)) + AnchorN; }

	/** Changes tempo from the next beat on; beats already played keep their times. */
	void SetBpm(double Bpm)
	{
		AnchorT = BeatTime(NextN);
		AnchorN = NextN;
		Period = 60.0 / Bpm;
	}
};

struct FJudge
{
	float Quality = 0.0f;  // 1 PERFECT, 0.7 GOOD, 0 MISS
	FString Word;
	double Offset = 0.0;   // seconds, + = late
	int32 Beat = 0;
	FLinearColor Color;
};

/** Judges a hit at time T (a timestamp, not a frame) against the nearest beat. */
FJudge JudgeHit(const FBeatClock& Clock, double T);

/** SABAY multiplier for Count kids hitting on the same beat (MULT, capped at 4). */
float SabayMult(int32 Count);
