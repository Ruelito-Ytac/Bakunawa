// Graybox Bakunawa (port of bakunawa.gd): a chain of spheres + a box head. ABakunawaGame drives
// Rise / Presence / Jaw / Flinch / RoarT / TongueT; this actor only poses it (in Godot space).
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Serpent.generated.h"

class UStaticMeshComponent;
class UMaterialInstanceDynamic;

UCLASS()
class ASerpent : public AActor
{
	GENERATED_BODY()

public:
	ASerpent();
	void Setup(const FVector& MoonPosG);
	virtual void Tick(float Dt) override;

	float SideX = 0.0f;
	float Rise = 0.0f;       // 0 = head under water, 1 = reared up at the moon
	float Presence = 0.0f;   // 0 = whole body hidden, 1 = coils break the surface
	float Jaw = 0.3f;        // 0 closed .. 1 wide open
	float Flinch = 0.0f;     // kicked up by noise, decays
	float RoarT = 0.0f;      // > 0 = head turned to the village, mouth wide
	float TongueT = 0.0f;    // > 0 = tongue shooting out at TongueTarget
	FVector TongueTarget = FVector::ZeroVector;

	/** Where the head is now (Godot space): the drum waves fly to it. */
	FVector HeadG() const { return HeadPosG; }

	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> BodyMat;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> EyeMat;

private:
	static constexpr int32 N = 44;
	FVector MoonPos = FVector::ZeroVector;
	float T = 0.0f;
	float JawRotX = 0.0f;
	FVector HeadPosG = FVector(0, -18, -42);

	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Segs;
	UPROPERTY() TObjectPtr<USceneComponent> Head;
	UPROPERTY() TObjectPtr<USceneComponent> JawPivot;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> TongueMesh;
};
