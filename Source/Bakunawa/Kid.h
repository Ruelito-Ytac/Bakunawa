// A kid with a pot (port of kid.gd). bPlayer = you (keyboard + mouse); otherwise a bot.
// bAuto = the player driven by the bot brain (sim / screenshot runs).
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Village.h"
#include "Kid.generated.h"

class ABakunawaGame;
class USpringArmComponent;
class UCameraComponent;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;

UCLASS()
class AKid : public ACharacter
{
	GENERATED_BODY()

public:
	AKid();

	void Setup(ABakunawaGame* InGame, bool bInPlayer, const FString& InName, const FLinearColor& InColor);

	virtual void Tick(float Dt) override;

	/** Feet position in Godot space. */
	FVector GPos() const;
	void SetGPos(const FVector& G);

	void TryHit(double TJudged);
	void PlayPot();
	void OnBeat(double NextBeatT);
	void Knock(const FVector& VelG);
	void PullOut();
	void FlingTo(const FVector& G);

	// set by the player controller each frame
	FVector2D MoveInput = FVector2D::ZeroVector;   // x = right, y = forward
	bool bJumpPressed = false;

	ABakunawaGame* Game = nullptr;
	bool bPlayer = false;
	bool bAuto = false;
	FString KidName = TEXT("Kid");
	FLinearColor Color = FLinearColor::Gray;

	// bot brain
	float PHit = 0.75f;
	bool bWaitForHelp = false;            // in the water: tread water, never climb out alone (Chapter 0's Caloy)
	float TimingSd = 0.07f;
	FVector Slot = FVector::ZeroVector;   // idle spot offset on the shore
	float React = 0.35f;                  // seconds before a bot notices a hazard
	float SlamReact = 0.35f;              // ...and a red circle (friends: slower, so a slam sometimes catches one)
	TArray<double> Planned;               // scheduled bot hit times

	float SwimT = -1.0f;
	float SwimLimit = 7.0f;               // climb out by yourself after this long
	float KnockT = 0.0f;
	double LockUntil = -1.0;
	Village::FInjury Hurt;                // down after a tail slam (friends only, the night village): no moving, no drumming

	// player camera (Godot radians)
	float CamYaw = 0.0f;
	float CamPitch = -0.1f;

	UPROPERTY() TObjectPtr<USpringArmComponent> Arm;
	UPROPERTY() TObjectPtr<UCameraComponent> Camera;
	UPROPERTY() TObjectPtr<USceneComponent> Body;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Pot;     // in the left hand
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Spoon;   // in the right hand

	/** Body yaw in Godot radians (0 = facing the sea). */
	float BodyYaw = 0.0f;

	/** Houses block you; bots and the auto-player walk through them. Call again after changing bAuto. */
	void ApplyCollisionForRole();

private:
	void TickSwim(float Dt);
	void TickWalk(float Dt);
	FVector Brain() const;
	void SetBodyYaw(float Yaw);
	void DriveAnim();
};
