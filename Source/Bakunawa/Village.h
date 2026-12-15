// The living village at night (docs/superpowers/specs/2026-12-15-night-village-design.md): who gets injured by a
// tail slam, how a heal works, where a villager runs out of a red circle and where they drift between beats.
// Pure functions, so the automation tests can pin them without a world. Godot space (metres, Y up, -Z = sea).
#pragma once

#include "CoreMinimal.h"
#include "Tune.h"

namespace Village
{
	/** An injury: down, no drumming, until HEAL_HITS good beats beside them or INJURY_SECS go by. */
	struct FInjury
	{
		bool bOn = false;
		float T = 0.0f;      // seconds down
		int32 Pips = 0;      // good beats of healing so far
	};

	/** Down now: T and Pips start from 0. */
	void Hurt(FInjury& I);

	/** One good beat beside them: a pip. True (and no longer hurt) on the pip that heals; false on nobody. */
	bool HealHit(FInjury& I);

	/** Time down. True (and no longer hurt) when they get up by themselves at INJURY_SECS; false on nobody. */
	bool TickInjury(FInjury& I, float Dt);

	/** A red circle just appeared at SlamC: does someone at Pos run out of it? Frozen (in the dark) and injured
	 *  people cannot. Reaches DODGE_SENSE past SLAM_R. */
	bool ShouldDodge(const FVector& Pos, const FVector& SlamC, bool bFrozen, bool bInjured);

	/** Inside the circle when the tail lands (ground plane). */
	bool Caught(const FVector& Pos, const FVector& SlamC);

	/** Where to run: SLAM_R + DODGE_OUT from SlamC, the way from SlamC to Pos (FallbackDir when they stand at the
	 *  centre). The point stays on land (z 1.6..34, x -40..40) and off the houses; when the straight way is blocked
	 *  (the shore, a house) it turns 60, 90, 120 degrees each side, then straight back: the first open way wins. */
	FVector DodgeTarget(const FVector& Pos, const FVector& SlamC, const FVector& FallbackDir);

	/** Seconds before reacting to a red circle, U in [0, 1]. */
	float ReactDelay(float U);

	/** Seconds a drumming villager stays at a spot before moving on, U in [0, 1]. */
	float DriftDelay(float U);

	/** A free spot within MaxR of From, U in [0, 1) picks among them; -1 if there is none. */
	int32 PickSpot(TArrayView<const FVector> Spots, TArrayView<const bool> Taken, const FVector& From, float MaxR, float U);

	/** Kids who can drum now: dry (not in the sea) and not hurt. Dry[i] and Hurt[i] describe kid i. */
	int32 ActiveCount(TArrayView<const bool> Dry, TArrayView<const bool> Hurt);

	/** Where awake villagers stand and drum: the two shore rows, plus clusters round the bell plaza and the inland
	 *  torches. Every spot is lit, off the houses, clear of the bell's reach and the drum, 1.4 m from the next. */
	TArray<FVector> StandSpots();
}
