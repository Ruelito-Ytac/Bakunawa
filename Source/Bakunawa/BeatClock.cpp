#include "BeatClock.h"

FJudge JudgeHit(const FBeatClock& Clock, double T)
{
	FJudge J;
	J.Beat = Clock.NearestBeat(T);
	J.Offset = T - Clock.BeatTime(J.Beat);
	const double A = FMath::Abs(J.Offset);
	if (A <= Tune::PERFECT_WIN)
	{
		J.Quality = 1.0f;
		J.Word = TEXT("PERFECT");
		J.Color = FLinearColor(1.0f, 0.9f, 0.4f);
	}
	else if (A <= Tune::GOOD_WIN)
	{
		J.Quality = 0.7f;
		J.Word = TEXT("GOOD");
		J.Color = FLinearColor(0.6f, 0.95f, 0.6f);
	}
	else
	{
		J.Quality = 0.0f;
		J.Word = TEXT("MISS");
		J.Color = FLinearColor(0.7f, 0.7f, 0.75f);
	}
	return J;
}

float SabayMult(int32 Count)
{
	return Tune::MULT[FMath::Clamp(Count, 0, 4)];
}
