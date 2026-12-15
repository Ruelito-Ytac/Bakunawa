// Graybox building blocks made from the engine's basic shapes, placed in Godot space
// (like the spike's _box / _cyl / _disc helpers). Sizes and positions are metres, Godot axes,
// relative to the parent component.
#pragma once

#include "CoreMinimal.h"

class AActor;
class USceneComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;

namespace Shapes
{
	UStaticMesh* CubeMesh();
	UStaticMesh* CylinderMesh();
	UStaticMesh* SphereMesh();

	UMaterialInterface* LitMaster();
	UMaterialInterface* TranslucentMaster();
	UMaterialInterface* UnlitMaster();
	UMaterialInterface* Load(const TCHAR* Path);

	/** Opaque lit material (M_Lit). */
	UMaterialInstanceDynamic* Lit(UObject* Outer, const FLinearColor& C, float Rough = 0.85f, float Metal = 0.0f);
	/** Lit material that glows (windows, eyes): Emissive = C * Energy. */
	UMaterialInstanceDynamic* Glow(UObject* Outer, const FLinearColor& C, float Energy = 3.0f);
	/** Unlit translucent (hazard circles, rings): alpha from C.A. */
	UMaterialInstanceDynamic* Flat(UObject* Outer, const FLinearColor& C);
	/** Unlit opaque (stars, flames). */
	UMaterialInstanceDynamic* Unlit(UObject* Outer, const FLinearColor& C, float Strength = 1.0f);

	/** Adds a static mesh component in Unreal units (relative to Parent, or the root if null). */
	UStaticMeshComponent* AddMesh(AActor* Owner, USceneComponent* Parent, UStaticMesh* Mesh, const FVector& LocU,
		const FVector& ScaleU, const FRotator& RotU, UMaterialInterface* Mat, bool bCollide = false);

	UStaticMeshComponent* Box(AActor* Owner, USceneComponent* Parent, const FVector& SizeG, const FVector& PosG,
		UMaterialInterface* Mat, bool bCollide = false);
	UStaticMeshComponent* Cyl(AActor* Owner, USceneComponent* Parent, float RTop, float RBot, float H,
		const FVector& PosG, UMaterialInterface* Mat);
	UStaticMeshComponent* Ball(AActor* Owner, USceneComponent* Parent, float R, const FVector& PosG,
		UMaterialInterface* Mat);
	UStaticMeshComponent* Disc(AActor* Owner, USceneComponent* Parent, float R, const FVector& PosG,
		UMaterialInterface* Mat);

	/** A ring painted on the ground (M_GroundRing; metres, turns per second): a soft line, dashed when Dashes > 0, a
	 *  disc filling out to Fill * Radius, a faint glow inside the line (Halo). Glow: its brightness (unlit). */
	struct FRing
	{
		FLinearColor Color = FLinearColor(1.0f, 0.85f, 0.5f);
		float Alpha = 1.0f, Glow = 1.0f;
		float Radius = 1.0f, Width = 0.1f, Soft = 0.02f;
		float Dashes = 0.0f, DashFill = 0.5f, Spin = 0.0f;
		float Fill = 0.0f, FillAlpha = 0.0f, Halo = 0.0f;
	};
	UMaterialInstanceDynamic* RingMat(UObject* Outer, const FRing& R);
	void SetRing(UMaterialInstanceDynamic* M, const FRing& R);
	/** A flat disc carrying a ring material, centred on the ring, a little wider than it. */
	UStaticMeshComponent* RingDisc(AActor* Owner, USceneComponent* Parent, const FVector& PosG, float Radius,
		UMaterialInterface* Mat);

	/** Box scale for a Godot-space size (cube mesh is 1 m). */
	inline FVector BoxScale(const FVector& SizeG) { return FVector(SizeG.Z, SizeG.X, SizeG.Y); }

	void SetColor(UMaterialInstanceDynamic* M, const FLinearColor& C);
	void SetEmissive(UMaterialInstanceDynamic* M, const FLinearColor& C, float Strength);

	/** Godot lerp_angle (radians). */
	float LerpAngle(float From, float To, float W);
	/** Normal-distributed random number (Godot randfn). */
	float RandN(float Mean, float Sd);
}
