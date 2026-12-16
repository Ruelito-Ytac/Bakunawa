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
		bool bLed = false;     // a village wave on a beat you rang the bell: louder (BELL_LEAD), gold
	};

	/** A resolved beat's waves: one per kid hit, plus one from the crowd (CrowdFrom) when villagers drum; the crowd's
	 *  is BELL_LEAD louder when the player rang the bell on this beat (the bell leads the village). */
	TArray<FWave> FromBeat(TArrayView<const FHitIn> Hits, int32 Banging, const FVector& CrowdFrom, double Now);

	/** The moon push a landing wave gives: its Push in the bite, nothing once the bite is over (CALL, win, loss). */
	float LandPush(const FWave& W, bool bBite);

	/** The flight path: a quadratic arc From -> To that bows over the straight line between them by 8 % of the ground
	 *  distance at U = 0.5, at most 4 m (a low skim over the sea that rises to a high head from below: kept in view). */
	FVector ArcPoint(const FVector& From, const FVector& To, float U);

	/** The crowd's big wave goes out on every 4th beat (the bar). */
	bool ChorusBeat(int32 Beat);

	/** Its size: 0.8 + 0.05 per drumming villager, at most 2.0. */
	float ChorusScale(int32 Banging);

	/** A drum wave's look (2026-12-16 v4, the user: the 2D arcs were "not that good"; made the way the Free Spells pack
	 *  makes its own: glowing meshes whose panning noise erodes them away, a flash and sparks). Each part: where on the
	 *  flight (U), a distance (Back, m: a spark's out from the hit), how big (Size, m: a front's sphere radius, a
	 *  sprite's side, a ring's diameter), how strong (Alpha, 0..1), a turn (Spin, radians: a spark's direction on
	 *  screen), how far its noise has eaten it (Erode, 0 whole .. 1 gone) and its band's width. A wave leaves with a
	 *  ring at its drum, flies as SOUND_FRONTS nested wavefronts (bands on concentric spheres, broken into turning
	 *  arcs: rings head-on, ")))" side-on), ranked lead to last, and lands as a white-hot flash, a shockwave ring and
	 *  its echo and a burst of sparks, all over in SOUND_IMPACT_SECS so the head is clear between beats. */
	struct FFxLook
	{
		float U = 0.0f, Back = 0.0f, Size = 0.0f, Alpha = 0.0f, Spin = 0.0f, Erode = 0.0f;
		float Width = 1.0f;   // a band's width, of its mesh's; a flash's height, of its length
		float Rays = 0.0f;    // a flash's X glare
	};
	constexpr int32 SOUND_FRONTS = 3;
	constexpr float SOUND_FRONT_STEP = 0.25f;        // each front's sphere this much of the lead's radius smaller
	// the front mesh (Tools/fxart_sound.py): a band on a unit sphere round +X, its middle at 40 degrees from the axis
	constexpr float SOUND_FRONT_RIM = 0.6427876f;    // sin 40: the band's radius round the axis, per sphere radius
	constexpr float SOUND_FRONT_DEPTH = 0.7660444f;  // cos 40: how far ahead of the sphere's centre the band is
	constexpr float SOUND_QUIET_ALPHA = 0.35f;       // a friend's or a villager's wave
	constexpr int32 SOUND_SPARKS = 12;
	constexpr float SOUND_SOURCE_U = 0.4f;           // the ring at the drum plays over this much of the flight
	constexpr float SOUND_IMPACT_SECS = 0.27f;       // a hit, flash to the echo's and the sparks' end
	constexpr float SOUND_ECHO_SECS = 0.07f;         // the echo ring follows the shockwave this much later
	constexpr float SOUND_QUIET_HIT = 0.35f;         // a friend's or a villager's hit: only its flash, this big
	constexpr float SOUND_ARC_MIN_SCREEN = 0.03f;    // near the drum your lead front spans at least this much of the view (FrontFloor)
	constexpr float SOUND_HIT_MIN_SCREEN = 0.09f;    // and a pot's hit flash (its sprite)
	constexpr float SOUND_HIT_MAX_SCREEN = 0.3f;     // a hit's ring at full size spans at most this much
	constexpr float SOUND_SOURCE_MAX_SCREEN = 0.15f; // and the ring at the drum
	/** Wavefront K (0 = the lead, the biggest) of a wave Scale big, U of the way out. */
	FFxLook Front(float U, int32 K, float Scale);
	/** How many fronts a wave draws: all for a loud wave (yours, the crowd's chorus on the bar), one quiet one
	 *  (SOUND_QUIET_ALPHA, no drum ring) for a friend's or a villager's: up to 8 waves fly on one beat. */
	int32 Fronts(bool bLoud);
	/** The ring at the drum or bell as the wave leaves, facing the way it goes (U of the way out). */
	FFxLook Source(float U, float Scale);
	/** The hit's white-hot flash, Age seconds after the landing. */
	FFxLook Flash(float Age, float Scale);
	/** The hit's shockwave ring (K = 0) and its echo (K = 1). */
	FFxLook Ring(float Age, int32 K, float Scale);
	/** Spark I of the hit's burst: Spin its direction on screen, Back how far out, Size the streak's length. */
	FFxLook Spark(float Age, int32 I, float Scale);
	/** When spark I is thrown, s after the hit. */
	float SparkBirth(int32 I);
	/** How much to grow a part Size m big, Dist m in front of a camera whose half view is TanHalfFov wide per metre,
	 *  so it spans at least MinSpan x sqrt(Scale) of the view's width: 1 when it already does (or is not in front). */
	float ScreenGrow(float Size, float Scale, float MinSpan, float Dist, float TanHalfFov);
	/** How much to shrink a part Size m big, Dist m in front of the camera, so it spans at most MaxSpan of the view's
	 *  width: 1 when it already does (or is not in front). */
	float ScreenShrink(float Size, float MaxSpan, float Dist, float TanHalfFov);
	/** How much of a part shows at screen height YNdc (-1 bottom, 1 top): none in the HUD's band at the top (the boss
	 *  bar and the moon readout, gold like the waves), all below it. */
	float TopFade(float YNdc);

	/** How far along its path (0 the drum, 1 the head) a wave U of its flight in is drawn: slow off the drum, where
	 *  the path crosses most of the screen, so you see it leave. */
	float PathAt(float U);

	/** The least share of the view's width a wave's lead front spans U of its flight in (ScreenGrow), bLoud for
	 *  yours: a small floor near the drum, none from halfway, so the fronts shrink into the head. */
	float FrontFloor(float U, bool bLoud);

	/** How much of a wave's innermost front shows, CosAxis the cosine of the angle between the camera's view of it
	 *  and its flight: none head-on (nested rings there read as a target). */
	float HeadOnInner(float CosAxis);

	/** A hit flash's height, of its length, when its wave's flight shows Share of its length on the screen: round
	 *  when the flight comes at the camera, stretched across it from the side. */
	float FlashWidth(float Share);

	/** Who made the night's noise (noise units): the grill's shares. Bell counts every bell wave, PlayerBell the
	 *  player's own. */
	struct FShare
	{
		float Player = 0.0f, Friends = 0.0f, Villagers = 0.0f, Bell = 0.0f, PlayerBell = 0.0f, Total = 0.0f;
		void Add(const FWave& W);
	};
}
