// Where the drum's rhythm can be played, and the rhythm lane's geometry (2026-12-15 design: the rhythm lane).
// A click bangs only at a rhythm spot: the bell, the door of a house that can be woken now, THE CALL, or a Chapter 0
// lesson. Pure functions, so the automation tests can pin them without a world.
#pragma once

#include "CoreMinimal.h"
#include "Tune.h"

namespace Rhythm
{
	enum class ESpot : uint8 { None, Bell, Door, Call, Lesson, Heal };

	struct FSpotIn
	{
		FVector KidG = FVector::ZeroVector;   // Godot space
		bool bDry = true;                     // not swimming
		bool bCall = false;                   // THE CALL is on
		bool bLesson = false;                 // a Chapter 0 rhythm lesson is on (the drum lesson, the bangka pull)
		TArray<FVector> WakeDoors;            // doors of the houses that can be woken now
		TArray<FVector> Injured;              // people down after a tail slam (the night village): a beat beside them heals
	};

	/** The spot a kid stands in: not dry -> None; then the call, a lesson, the bell, someone injured within HEAL_R,
	 *  a door. */
	ESpot Spot(const FSpotIn& In);

	/** Every dry kid within BELL_REACH of the bell rings it: there is no single ringer. */
	bool AtBell(const FVector& KidG, bool bDry);

	/** Beats of lead on the lane: a circle enters at the right end this many beats before its hit time. */
	constexpr int32 LEAD_BEATS = 3;

	/** A circle's place on the lane: 0 at the hit point, 1 at the right end, below 0 once past it. The circle is on
	 *  the hit point at clock time BeatT + Shift, Shift = the latency and timing offset that PlayerHitTime takes off. */
	float LanePos(double BeatT, double Clock, double Period, double Shift);

	/** A beat's kid noise: the plain sum of the hits (no SABAY multiplier). */
	float BeatNoise(TArrayView<const float> HitNoise);
}
