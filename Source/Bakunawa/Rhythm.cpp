#include "Rhythm.h"

namespace Rhythm
{
	ESpot Spot(const FSpotIn& In)
	{
		if (!In.bDry)
		{
			return ESpot::None;
		}
		if (In.bCall)
		{
			return ESpot::Call;
		}
		if (In.bLesson)
		{
			return ESpot::Lesson;
		}
		if (AtBell(In.KidG, true))
		{
			return ESpot::Bell;
		}
		for (const FVector& P : In.Injured)
		{
			if (FlatDist(In.KidG, P) <= Tune::HEAL_R)
			{
				return ESpot::Heal;
			}
		}
		for (const FVector& Door : In.WakeDoors)
		{
			if (FlatDist(In.KidG, Door) < Tune::WAKE_R)
			{
				return ESpot::Door;
			}
		}
		return ESpot::None;
	}

	bool AtBell(const FVector& KidG, bool bDry)
	{
		return bDry && FlatDist(KidG, Tune::BELL_POS) <= Tune::BELL_REACH;
	}

	float LanePos(double BeatT, double Clock, double Period, double Shift)
	{
		return float((BeatT + Shift - Clock) / (Period * LEAD_BEATS));
	}

	float BeatNoise(TArrayView<const float> HitNoise)
	{
		float Sum = 0.0f;
		for (const float N : HitNoise)
		{
			Sum += N;
		}
		return Sum;
	}
}
