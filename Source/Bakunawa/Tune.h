// Bakunawa: every tuning number from the Godot spike (main.gd / kid.gd), copied verbatim.
// Game logic runs in the spike's space: metres, +Y up, -Z towards the sea (Godot).
// G2U() converts to Unreal space (cm, +Z up, +X towards the sea) only when placing things.
#pragma once

#include "CoreMinimal.h"

namespace Tune
{
	// beat
	constexpr double BPM = 96.0;
	constexpr double BPM_LATE = 108.0;
	constexpr double LATE_AT = 110.0;          // seconds after the rise when the drum speeds up
	constexpr double PERFECT_WIN = 0.07;
	constexpr double GOOD_WIN = 0.14;
	constexpr double FIRST_BEAT_T = 3.0;       // clock time of beat 0

	// match flow
	constexpr double WARMUP_TIME = 8.0;
	constexpr double RISE_TIME = 3.0;
	constexpr double BITE_BASE = 0.016;        // moon eaten per second at the rise... (grill 2026-12-16: 0.018 lost 1 in 10 good nights)
	constexpr double BITE_RAMP = 0.0001;       // ...plus this much more per second after it
	constexpr double K_PUSH = 0.0016;          // moon pushed back per unit of noise
	constexpr double K_CALL = 0.0011;          // IBALIK filled per unit of noise
	constexpr double KID_CALL_SHARE = 0.4;     // kids alone fill IBALIK slowly: you need the village
	constexpr float POT_STRENGTH = 1.0f;
	constexpr float BELL_STRENGTH = 3.0f;      // the bell is the main attack (2026-12-15 night village; was 2.2)
	constexpr float BELL_LEAD = 3.0f;          // ...and it leads the village: on a beat you ring it, every drummer is this much louder
	constexpr float BELL_REACH = 2.6f;        // every dry kid this close to the bell rings it
	constexpr float BELL_WAKE = 0.35f;         // each bell hit nudges every sleeping house within BELL_WAKE_R
	constexpr float BELL_WAKE_R = 16.0f;
	constexpr float VILLAGER_NOISE = 0.35f;    // per family member banging (not frozen), per beat
	constexpr float WAKE_NEED = 6.0f;          // grill (2026-12-16): 5 let waking every house beat the bell, 7 kept you off it
	constexpr float LIGHT_SLEEP_NEED = 2.0f;   // a family scared back home wakes faster
	constexpr float WAKE_R = 3.8f;
	constexpr float TORCH_LIGHT_R = 11.0f;
	constexpr float TORCH_USE_R = 2.6f;
	constexpr float PULL_R = 3.4f;
	constexpr float SWIM_AUTO = 7.0f;
	constexpr double SLAM_TELE = 1.8;
	constexpr float SLAM_R = 5.5f;
	constexpr double ROAR_TELE = 1.3;
	constexpr float ROAR_DARK_R = 13.5f;
	constexpr double TONGUE_TRACK = 1.4;
	constexpr double TONGUE_LOCK = 0.7;
	constexpr float TONGUE_R = 2.2f;
	constexpr int32 CALL_NEED_KIDS = 2;
	constexpr float CALL_FAIL_KEEP = 0.6f;

	// the living village at night (docs/superpowers/specs/2026-12-15-night-village-design.md)
	constexpr float HEAL_R = 2.2f;             // a good beat this close to an injured person adds a heal pip
	constexpr int32 HEAL_HITS = 2;             // pips to get someone back up
	constexpr float INJURY_SECS = 25.0f;       // unhealed, they get up by themselves after this long
	constexpr float DODGE_SENSE = 0.5f;        // villagers this far past SLAM_R still run out of a red circle
	constexpr float DODGE_OUT = 1.5f;          // they run to SLAM_R + this from its centre
	constexpr float DODGE_SPEED = 4.8f;        // a scared run (grill: 6 m/s escaped 98 %, 3.4 only 33 %, 4.6 60 %, 5.0 75 %)
	constexpr float DODGE_REACT_MIN = 0.3f;    // seconds before a villager reacts to a red circle
	constexpr float DODGE_REACT_MAX = 1.2f;
	constexpr float DRIFT_MIN = 12.0f;         // a drumming villager moves to another spot every 12-20 s (grill r2: 8-16 lost 6-7 %)
	constexpr float DRIFT_MAX = 20.0f;
	constexpr float DRIFT_R = 8.0f;
	constexpr float FRIEND_HEAL_R = 16.0f;     // friends go to help a hurt villager this close (from the bell: most of the shore)
	constexpr double WAVE_FLIGHT = 0.6;        // a drum wave lands on the Bakunawa this long after its beat resolves
	constexpr int32 WAVE_FX_MAX = 14;          // drum-wave effects in flight at once (the logic never drops a wave)
	constexpr int32 WAKE_TARGET = 6;           // the guidance says "wake the houses" until this many are awake
	constexpr double GUIDE_HOLD = 1.5;         // a new objective waits this long before replacing the shown one
	constexpr float GUIDE_BELL_EATEN = 0.45f;  // this much of the moon gone: the guidance sends you to the bell, houses or not
	constexpr float GUIDE_HEAL_R = 14.0f;      // the guidance sends you to an injured person this close
	constexpr float GUIDE_TORCH_R = 18.0f;     // ...and to a torch leaving a family in the dark this close

	// world layout (Godot space)
	constexpr float SEA_Y = -1.2f;
	constexpr float DOCK_XS[3] = { -24.0f, 0.0f, 24.0f };
	inline const FVector MOON_POS(0.0, 30.0, -160.0);
	constexpr float MOON_R = 14.0f;
	inline const FVector BELL_POS(5.5, 0.0, 8.0);
	inline const FVector2D HOUSE_SPOTS[12] = {
		{ -34, 11 }, { -22, 12 }, { -10, 14 }, { 10, 14 }, { 22, 12 }, { 34, 11 },
		{ -30, 24 }, { -17, 27 }, { -5, 30 }, { 8, 27 }, { 20, 30 }, { 32, 24 } };
	inline const FVector TORCH_SPOTS[9] = {
		{ -33, 0, 2.5 }, { -20, 0, 2.5 }, { -7, 0, 2.5 }, { 7, 0, 2.5 }, { 20, 0, 2.5 }, { 33, 0, 2.5 },
		{ -16, 0, 19.5 }, { 16, 0, 19.5 }, { 0, 0, 22.5 } };

	// kid (kid.gd)
	constexpr float GRAVITY = 20.0f;
	constexpr float JUMP = 7.0f;
	constexpr float SPEED = 6.0f;
	constexpr float SWIM_SPEED = 2.2f;
	constexpr float SELF_CLIMB = 3.0f;         // at the edge you climb out by yourself after this long
	constexpr float KID_RADIUS = 0.4f;
	constexpr float KID_HEIGHT = 1.6f;
}

/** Godot space (m, Y up, -Z = sea) -> Unreal space (cm, Z up, +X = sea). */
inline FVector G2U(const FVector& G) { return FVector(-G.Z, G.X, G.Y) * 100.0; }

/** Unreal space -> Godot space. */
inline FVector U2G(const FVector& U) { return FVector(U.Y, U.Z, -U.X) / 100.0; }

/** Godot yaw (rotation.y, radians, 0 = facing -Z) -> Unreal yaw in degrees (0 = facing +X). */
inline double GYawToUYaw(double GodotYaw) { return -FMath::RadiansToDegrees(GodotYaw); }

/** Godot's move_toward for floats. */
inline float MoveToward(float From, float To, float Delta)
{
	return FMath::Abs(To - From) <= Delta ? To : From + FMath::Sign(To - From) * Delta;
}

/** Distance on the ground plane (Godot x/z). */
inline float FlatDist(const FVector& A, const FVector& B) { return FVector2D(A.X - B.X, A.Z - B.Z).Size(); }
