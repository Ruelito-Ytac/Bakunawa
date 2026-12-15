// Native animation for the kids, villagers and Lolo: template-mannequin clips for the legs, IK for the arms
// (a pot in the left hand, a spoon in the right that strikes it on the beat). No AnimBlueprint.
#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "BonePose.h"
#include "KidAnim.generated.h"

class UAnimSequence;
class USkeletalMeshComponent;
class UStaticMeshComponent;
struct FReferenceSkeleton;

/** What the hands hold. */
enum class EAnimHold : uint8
{
	Pot,    // pot in the left hand, spoon in the right
	Drum,   // Lolo: both hands strike the drum in front
	None,   // empty hands (clip arms)
};

/** Everything the anim reads from gameplay, set once per frame. */
struct FAnimDrive
{
	float Speed = 0.0f;      // ground speed, cm/s (world, before the mesh scale)
	bool bAir = false;       // jumping / falling
	bool bSwim = false;      // in the sea
	bool bKnock = false;     // thrown by a tail slam
	bool bCheer = false;     // the moon is saved (strikes then bounce the cheer on the beat)
	bool bCower = false;     // frozen in the dark (still) or running home scared (moving: arms up)
	bool bHurt = false;      // injured by a tail slam (the night village): down low, holding the hurt arm
	EAnimHold Hold = EAnimHold::Pot;
};

namespace KidPose
{
	/** Spoon stroke after a strike: 0 = ready (raised), 1 = contact with the pot. Fast down, short hold, slower up. */
	float StrikeOffset(float SecondsSinceStrike);
	/** How much the spoon arm follows the strike IK: engaged (banging lately), or mid-stroke from a relaxed carry. */
	float SpoonWeight(float Engaged, float SecondsSinceStrike);

	/** A hand in its own bone space, from the reference skeleton: wrist->knuckles, pinky->index, palm normal, palm centre. */
	struct FHandFrame
	{
		FVector F = FVector::ForwardVector;
		FVector A = FVector::RightVector;
		FVector N = FVector::UpVector;
		FVector Palm = FVector::ZeroVector;
	};
	bool HandFrame(const FReferenceSkeleton& R, bool bLeft, FHandFrame& Out);
	/** The pot relative to hand_l and the spoon relative to hand_r (with their scales). */
	FTransform PotGrip(const FHandFrame& H);
	FTransform SpoonGrip(const FHandFrame& H);
	/** Puts the pot in the left hand and the spoon in the right (components on the mesh's owner). */
	void AddProps(USkeletalMeshComponent* Sk, TObjectPtr<UStaticMeshComponent>& OutPot, TObjectPtr<UStaticMeshComponent>& OutSpoon);
}

/** Game-thread data handed to the worker-thread pose code. */
struct FKidAnimProxy : public FAnimInstanceProxy
{
	FKidAnimProxy() = default;
	explicit FKidAnimProxy(UAnimInstance* Instance) : FAnimInstanceProxy(Instance) {}

	virtual void Initialize(UAnimInstance* InAnimInstance) override;
	virtual void PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds) override;
	virtual void Update(float DeltaSeconds) override;
	virtual bool Evaluate(FPoseContext& Output) override;

private:
	void Locomotion(FPoseContext& Output);
	/** Pelvis pitch / crouch / swim kick, feet kept planted where they should be. */
	void Body(FCSPose<FCompactPose>& CS);
	/** Hands: pot + spoon or drum, then the reaction layers (swim, panic, cower, cheer) blended over them. */
	void Arms(FCSPose<FCompactPose>& CS);

	// clips (rooted by Mannequin)
	const UAnimSequence* IdleSeq = nullptr;
	const UAnimSequence* WalkSeq = nullptr;
	const UAnimSequence* JogSeq = nullptr;
	const UAnimSequence* FallSeq = nullptr;

	FAnimDrive Drive;
	float MeshScale = 1.0f;
	int32 SeenStrikes = 0;
	bool bAccent = false;

	// state advanced in Update
	float IdleT = 0.0f;
	float FallT = 0.0f;
	float Phase = 0.0f;          // gait phase 0..1 (left foot down at 0), shared by walk and jog
	float WWalk = 0.0f;          // idle -> walk
	float WJog = 0.0f;           // walk -> jog
	float WAir = 0.0f;
	float SinceStrike = 10.0f;
	float SinceL = 10.0f, SinceR = 10.0f;   // per hand (the drum alternates hands, both on accents)
	float WEngaged = 0.0f;       // spoon up and pot in front (banging lately) vs relaxed carry
	float WSwim = 0.0f, WKnock = 0.0f, WCheer = 0.0f, WCower = 0.0f, WHurt = 0.0f;
	float SwimPhase = 0.0f;

	// reference-pose facts, mesh space, taken once from the skeleton
	FTransform RefChest;
	KidPose::FHandFrame HandL, HandR;
	FTransform PotGripL;   // pot relative to hand_l, without its scale
	bool bRefOk = false;
};

UCLASS(Transient, NotBlueprintable)
class UKidAnim : public UAnimInstance
{
	GENERATED_BODY()

public:
	void SetDrive(const FAnimDrive& InDrive) { Drive = InDrive; }
	/** A hit on the beat: the spoon comes down now. */
	void Strike(bool bInAccent) { ++Strikes; bAccent = bInAccent; }

	FAnimDrive Drive;
	int32 Strikes = 0;
	bool bAccent = false;

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override { return new FKidAnimProxy(this); }
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) override { delete InProxy; }
};
