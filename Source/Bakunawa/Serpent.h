// The Bakunawa: the Tripo serpent (one rigged mesh, Tools/serpent_rig.py), every bone posed here each frame from
// SerpentPose (docs/superpowers/specs/2026-12-16-bakunawa-model-design.md). ABakunawaGame drives Rise / Presence /
// Jaw / Flinch / RoarT / TongueT / AimT and starts the tail slams; this actor moves the head and lets the body follow.
// Logic in Godot space.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SerpentPose.h"
#include "Serpent.generated.h"

class UPoseableMeshComponent;
class UMaterialInstanceDynamic;

UCLASS()
class ASerpent : public AActor
{
	GENERATED_BODY()

public:
	ASerpent();
	void Setup(const FVector& MoonPosG);
	virtual void Tick(float Dt) override;

	float Rise = 0.0f;       // 0 = head under water, 1 = reared up at the moon
	float Presence = 0.0f;   // 0 = coils sunk out of sight, 1 = coils break the surface
	float Jaw = 0.3f;        // 0 closed .. 1 wide open
	float Flinch = 0.0f;     // kicked up by noise, decays (the head snaps back, a ripple runs down the body)
	float RoarT = 0.0f;      // > 0 = lunging at the village, mouth wide
	float AimT = 0.0f;       // > 0 = the head tracks TongueTarget, the tongue flicking (a tongue attack aiming)
	float TongueT = 0.0f;    // > 0 = tongue shooting out at TongueTarget
	FVector TongueTarget = FVector::ZeroVector;

	/** The middle of the head (Godot space): the drum waves fly to it. */
	FVector HeadG() const;

	/** Starts a tail slam at TargetG (Godot space, on the ground). Returns where the tail will land: the target, or
	    if it is past the tail's reach the nearest place toward the sea that it reaches. The tail lands at
	    SerpentPose::SLAM_HIT (= Tune::SLAM_TELE) after this call. */
	FVector StartSlam(const FVector& TargetG);

	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> BodyMat;

private:
	SerpentPose::FIn Input() const;
	void PoseBones();

	FVector MoonPos = FVector::ZeroVector;
	float T = 0.0f;
	FVector JointG = FVector(0, -18, -42);   // the skull base
	FVector FwdG = FVector(0, 0, -1);        // where the head points
	float Lunge = 0.0f;                      // 0..1: the head leaning in toward the shore (roar, tongue)
	float JawAngle = 0.0f;                   // radians
	float TongueOut = 0.0f;                  // 0 in the jaw .. 0.2 aimed (flicking) .. 1 fork tip on the target
	float LastFlinch = 0.0f;
	float RippleAge = -1.0f;
	float FlinchAfter = 0.0f;                // Flinch after the last tick's decay: any rise since is a drum wave landing
	float HitAge = -1.0f;                    // s since a drum wave landed (the scales' flash), < 0: none
	bool bHitGlowing = false;
	FLinearColor RimRest = FLinearColor(0.55f, 0.6f, 0.75f);   // M_Serpent's rim, read from it at Setup
	float RimRestK = 0.25f;
	float SlamAge = -1.0f;                   // < 0: no slam
	SerpentPose::FSlamPlan Plan;

	// the mesh: rest pose in component space, its spine's rest frames, the mesh units -> cm scale
	UPROPERTY() TObjectPtr<UPoseableMeshComponent> Body;
	TArray<FTransform> RestCS;
	TArray<int32> Parent;
	TArray<int32> Spine;
	TArray<FQuat> RestQ;
	TArray<float> BoneS;
	int32 HeadBone = INDEX_NONE, JawBone = INDEX_NONE;
	int32 TongueBone[3] = { INDEX_NONE, INDEX_NONE, INDEX_NONE };
	int32 TongueAxis = 0;    // tongue_1's local axis along its length
	FVector ForkLocal = FVector::ZeroVector;   // the fork's length along its bone, in tongue_2's frame
	double MeshScale = 1.0;
};
