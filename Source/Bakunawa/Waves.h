// Drum waves (docs/superpowers/specs/2026-12-15-night-village-design.md): every resolved beat sends waves from the
// drummers to the Bakunawa's head. They land WAVE_FLIGHT later and only then push the moon back, fill IBALIK and make
// it flinch, by exactly what the beat used to do at once. Pure functions; Godot space.
#pragma once

#include "CoreMinimal.h"
#include "Tune.h"

namespace Waves
{
	enum class EKind : uint8 { Pot, Bell, Village };
	enum class ESource : uint8 { Player, Friend, Villagers };

	/** One kid's good hit on a beat: where it came from, its noise (strength x quality), at the bell or a pot. */
	struct FHitIn
	{
		FVector From = FVector::ZeroVector;
		float Noise = 0.0f;
		bool bBell = false;
		bool bPlayer = false;
	};

	struct FWave
	{
		EKind Kind = EKind::Pot;
		ESource Source = ESource::Friend;
		FVector From = FVector::ZeroVector;
		float Noise = 0.0f;
		float Push = 0.0f;     // moon eaten taken back on landing
		float Call = 0.0f;     // IBALIK filled on landing
		float Flinch = 0.0f;   // the serpent's flinch on landing
		double LandT = 0.0;
	};

	/** A resolved beat's waves: one per kid hit, plus one from the crowd (CrowdFrom) when villagers drum. */
	TArray<FWave> FromBeat(TArrayView<const FHitIn> Hits, int32 Banging, const FVector& CrowdFrom, double Now);

	/** The moon push a landing wave gives: its Push in the bite, nothing once the bite is over (CALL, win, loss). */
	float LandPush(const FWave& W, bool bBite);

	/** The flight path: a quadratic arc From -> To that peaks at U = 0.5, max(From.Y, To.Y) + a quarter of the
	 *  ground distance, at most 14 m higher. */
	FVector ArcPoint(const FVector& From, const FVector& To, float U);

	/** Who made the night's noise (noise units): the grill's shares. Bell counts every bell wave, PlayerBell the
	 *  player's own. */
	struct FShare
	{
		float Player = 0.0f, Friends = 0.0f, Villagers = 0.0f, Bell = 0.0f, PlayerBell = 0.0f, Total = 0.0f;
		void Add(const FWave& W);
	};
}
