// The Bakunawa's body as one inextensible chain (docs/superpowers/specs/2026-12-16-bakunawa-model-design.md).
// The rigged Tripo model (Tools/serpent_rig.py) has 40 spine bones from the skull base to the tail tip. The body is
// a swimmer: from the skull base it moves 0.25 m at a time toward a guide line, and it never turns tighter than its
// own thickness allows. So every bone keeps its distance from the skull along the body, no bend is tighter than
// BEND_K x the local body radius, and a moving head drags the coils along by itself.
// It swims like a sea snake: reared up, the head sways like a cobra's on a long neck that curves down and sideways
// into the sea; behind it the guide (a little way along the coast, a U-turn toward the shore and back past the head)
// carries humps that break the surface and run toward the tail, and a side-to-side S that grows toward the tail; the
// tail's last stretch lifts out of the water and flicks. A slam pulls it taut: humps, S and flick sink as the tail
// dives, and come back as it slides home.
// A tail slam bends the guide: from a branch point on the coils it dives under water to the shore, stands up out of
// the sea as a column, winds up over the water and swings down onto the target over the roofs. The branch point is
// planned once per slam (PlanSlam: the least body that reaches); every frame only the depth of the hidden dive is
// solved, so the tail tip lands on its goal without any part of the body jumping.
// Pure functions; Godot space (metres, Y up, -Z = sea).
#pragma once

#include "CoreMinimal.h"

namespace SerpentPose
{
	constexpr float LENGTH = 165.0f;              // snout to tail tip (m): the tail reaches everywhere you can stand, the reared
	                                              // neck taking 25 m of it (2026-12-16 grills)
	// the rigged model (Tools/serpent_rig.py, Tripo 6b7d3af7), in its own units: a 1.0 long mesh, head at +x
	constexpr float MODEL_LEN = 0.9995f;
	constexpr float MODEL_SKULL = 0.33f;          // the skull base (the neck joint)
	constexpr float MODEL_TAIL = -0.4998f;        // the tail tip
	constexpr float MODEL_SNOUT = 0.4998f;
	constexpr int32 SPINE_N = 40;                 // spine bones, skull base to tail tip
	constexpr float BEND_K = 1.45f;               // the swimmer never bends tighter than this x the local body radius
	constexpr float BEND_MIN = 1.3f;              // ...and the tests hold it to at least this
	constexpr float STEP = 0.25f;                 // the swimmer's step (m)
	constexpr float FINE_STEP = 0.5f;             // FOut::Fine spacing (m)
	constexpr float SINK = 7.0f;                  // Presence 0 sinks the coils this far

	// a slam, in seconds since it began. Under water (before DIP, after BACK) the tail slides along its route; above
	// the shore column it follows an exact goal: up to the hover, wind-up, strike (lands at HIT = Tune::SLAM_TELE),
	// lies on the target, is lifted back over the roofs into the column, then slides home under water until END.
	constexpr float SLAM_DIP = 1.0f, SLAM_UP = 1.15f, SLAM_HOVER = 1.4f, SLAM_HIT = 1.8f, SLAM_LIE = 2.3f,
		SLAM_BACK = 2.8f, SLAM_END = 4.4f;

	// the head (Serpent.cpp): risen it rears its skull base this high, swaying side to side and bobbing; a lunge (roar,
	// aiming the tongue) leans it in toward the shore and up, holding steadier
	constexpr float HEAD_Y = 18.0f;               // m: room for a neck that curves (it is 10 m thick)
	constexpr float SWAY_X = 3.5f, SWAY_Z = 1.5f, SWAY_W = 0.5f;   // m, m, rad/s: a 12.6 s sway
	constexpr float LUNGE_Y = 6.0f;               // m up at full lunge: the open jaw of a head looking down at a kid stays out of the sea
	constexpr float LUNGE_Z = 12.0f;              // m toward the shore at full lunge

	/** The skull base (Godot space) at Rise 0..1, T seconds, Lunge 0..1 (smoothed) and Flinch 0..1. */
	FVector HeadJoint(float Rise, float T, float Lunge, float Flinch);

	/** The scales' flash when a drum wave lands, Age seconds after it (< 0: no hit): 1 .. 0. */
	float HitGlow(float Age);
	constexpr float HIT_GLOW = 0.08f;             // s: an instant, on a beat that lands...
	constexpr float HIT_GAP = 0.4f;               // s: ...at most this often
	/** Does a drum wave landing HitAge s after the last flash (< 0: none yet) flash the scales again? */
	bool HitFlashes(float HitAge);

	/** Model units -> metres. */
	inline float Scale() { return LENGTH / MODEL_LEN; }
	/** Skull base to tail tip (m). */
	inline float BodyLen() { return (MODEL_SKULL - MODEL_TAIL) * Scale(); }
	/** Skull base to snout (m). */
	inline float HeadLen() { return (MODEL_SNOUT - MODEL_SKULL) * Scale(); }
	/** The body's radius S metres behind the skull base (fins and gill frills left out). */
	float Radius(float S);
	/** The spine bones' rest distances from the skull base (m): SPINE_N bones, then the tail tip. */
	TArray<float> DefaultBoneS();

	/** A slam's plan (PlanSlam, once when it starts): where the tail lands and how much body it takes. */
	struct FSlamPlan
	{
		bool bValid = false;
		FVector Target = FVector::ZeroVector;   // ground level
		float UTop = 0.0f;                      // branch (m along the coils' guide) that reaches the shore column
		float UHit = 0.0f;                      // ...that reaches every phase of the strike
	};

	struct FIn
	{
		FVector Joint = FVector(0, 0, -42);   // the skull base
		FVector Fwd = FVector(0, 0, -1);      // where the head points (unit)
		float Presence = 1.0f;                // 0 = coils under water, 1 = breaking the surface
		float T = 0.0f;                       // seconds (the swimming waves)
		float Dir = 1.0f;                     // the coils run to +X (1) or -X (-1) from under the head
		float RippleAge = -1.0f;              // seconds since a flinch (< 0: none)
		bool bSlam = false;
		FSlamPlan Slam;
		float SlamAge = 0.0f;                 // seconds since the slam began
	};

	struct FOut
	{
		TArray<FVector> P;      // per entry of BoneS
		TArray<FVector> Tan;    // toward the tail (unit)
		TArray<FVector> Up;     // the back's side (unit, perpendicular to Tan)
		TArray<FVector> Fine;   // the chain every FINE_STEP m from the skull to the tail tip (the checks)
		float SlamBranch = -1.0f;   // the slam's branch point on the guide (m); < 0: no slam
		float SlamMiss = 0.0f;      // how far the tail passes from its goal (m)
		bool bReach = true;         // false: the tail fell short of its goal this frame
	};

	void Pose(const TArray<float>& BoneS, const FIn& In, FOut& Out);

	/** Plans a slam at Target from the head in In (bValid false: out of the tail's reach). */
	FSlamPlan PlanSlam(const FIn& In, const FVector& Target);
	/** The target itself if a slam there can be planned, else the nearest such point toward the sea. */
	FVector Reachable(const FIn& In, const FVector& Target);
	/** Where the tail tip is aimed at the hit (the target, raised to the tail's thickness). */
	FVector HitPoint(const FVector& Target);

	/** Smallest (curvature radius / body radius) along Out.Fine (the tests' bend check). */
	float MinBendRatio(const FOut& Out);
	/** Largest relative error between Out.Fine's neighbours and FINE_STEP: any stretch or squash of the body. */
	float MaxSpacingError(const FOut& Out);

	/** Turns Cur toward Want by at most MaxRadPerSec * Dt (unit vectors; opposite vectors turn about world up). */
	// The tongue (tongue_0 root, tongue_1 middle, tongue_2 fork; component-space transforms, any one unit) shot at Target.
	// ForkLocal: the fork's own length along its bone, in tongue_2's frame. Out01 0 = at rest in the jaw, 1 = the
	// fork tip on the target; up to 0.2 it only turns there (an aimed flick). Only the middle stretches (along its bone axis Axis, 0/1/2 = X/Y/Z) and thins; while
	// out the tongue points straight at the target, so the tip flies there and back on one line.
	void ShootTongue(FTransform (&B)[3], const FVector& ForkLocal, const FVector& Target, int32 Axis, float Out01);

	FVector TurnToward(const FVector& Cur, const FVector& Want, float MaxRadPerSec, float Dt);
}
