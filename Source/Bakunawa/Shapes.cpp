#include "Shapes.h"
#include "Tune.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace Shapes
{
	static UStaticMesh* LoadMesh(const TCHAR* Path)
	{
		return LoadObject<UStaticMesh>(nullptr, Path);
	}

	UStaticMesh* CubeMesh() { static TWeakObjectPtr<UStaticMesh> M; if (!M.IsValid()) M = LoadMesh(TEXT("/Engine/BasicShapes/Cube.Cube")); return M.Get(); }
	UStaticMesh* CylinderMesh() { static TWeakObjectPtr<UStaticMesh> M; if (!M.IsValid()) M = LoadMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder")); return M.Get(); }
	UStaticMesh* SphereMesh() { static TWeakObjectPtr<UStaticMesh> M; if (!M.IsValid()) M = LoadMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere")); return M.Get(); }

	UMaterialInterface* Load(const TCHAR* Path) { return LoadObject<UMaterialInterface>(nullptr, Path); }
	UMaterialInterface* LitMaster() { return Load(TEXT("/Game/Bakunawa/Materials/M_Lit.M_Lit")); }
	UMaterialInterface* TranslucentMaster() { return Load(TEXT("/Game/Bakunawa/Materials/M_Translucent.M_Translucent")); }
	UMaterialInterface* UnlitMaster() { return Load(TEXT("/Game/Bakunawa/Materials/M_Unlit.M_Unlit")); }

	UMaterialInstanceDynamic* Lit(UObject* Outer, const FLinearColor& C, float Rough, float Metal)
	{
		UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(LitMaster(), Outer);
		M->SetVectorParameterValue(TEXT("Color"), C);
		M->SetScalarParameterValue(TEXT("Roughness"), Rough);
		M->SetScalarParameterValue(TEXT("Metallic"), Metal);
		return M;
	}

	UMaterialInstanceDynamic* Glow(UObject* Outer, const FLinearColor& C, float Energy)
	{
		UMaterialInstanceDynamic* M = Lit(Outer, C, 0.6f, 0.0f);
		SetEmissive(M, C, Energy);
		return M;
	}

	UMaterialInstanceDynamic* Flat(UObject* Outer, const FLinearColor& C)
	{
		UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(TranslucentMaster(), Outer);
		M->SetVectorParameterValue(TEXT("Color"), C);
		M->SetScalarParameterValue(TEXT("Strength"), 0.35f);   // unlit: keep ground marks below the moonlit scene's brightness
		return M;
	}

	UMaterialInstanceDynamic* Unlit(UObject* Outer, const FLinearColor& C, float Strength)
	{
		UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(UnlitMaster(), Outer);
		M->SetVectorParameterValue(TEXT("Color"), C);
		M->SetScalarParameterValue(TEXT("Strength"), Strength);
		return M;
	}

	UMaterialInstanceDynamic* RingMat(UObject* Outer, const FRing& R)
	{
		UMaterialInterface* Master = Load(TEXT("/Game/Bakunawa/Materials/M_GroundRing.M_GroundRing"));
		if (!Master)
		{
			// no ring material (assets not remade): a flat translucent disc, as before
			return Flat(Outer, FLinearColor(R.Color.R, R.Color.G, R.Color.B, 0.3f * R.Alpha));
		}
		UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(Master, Outer);
		SetRing(M, R);
		return M;
	}

	void SetRing(UMaterialInstanceDynamic* M, const FRing& R)
	{
		if (!M)
		{
			return;
		}
		M->SetVectorParameterValue(TEXT("Color"), R.Color);
		M->SetScalarParameterValue(TEXT("Alpha"), R.Alpha);
		M->SetScalarParameterValue(TEXT("Glow"), R.Glow);
		M->SetScalarParameterValue(TEXT("Radius"), R.Radius * 100.0f);
		M->SetScalarParameterValue(TEXT("Width"), R.Width * 100.0f);
		M->SetScalarParameterValue(TEXT("Soft"), R.Soft * 100.0f);
		M->SetScalarParameterValue(TEXT("Dashes"), R.Dashes);
		M->SetScalarParameterValue(TEXT("DashFill"), R.DashFill);
		M->SetScalarParameterValue(TEXT("Spin"), R.Spin);
		M->SetScalarParameterValue(TEXT("Fill"), R.Fill);
		M->SetScalarParameterValue(TEXT("FillAlpha"), R.FillAlpha);
		M->SetScalarParameterValue(TEXT("Halo"), R.Halo);
		// the fallback (M_Translucent) reads Color's alpha
		M->SetScalarParameterValue(TEXT("Strength"), R.Glow * 0.35f);
	}

	UStaticMeshComponent* RingDisc(AActor* Owner, USceneComponent* Parent, const FVector& PosG, float Radius,
		UMaterialInterface* Mat)
	{
		UStaticMeshComponent* C = Disc(Owner, Parent, Radius + 0.3f, PosG, Mat);
		C->SetTranslucentSortPriority(5);
		return C;
	}

	void SetColor(UMaterialInstanceDynamic* M, const FLinearColor& C)
	{
		if (M) M->SetVectorParameterValue(TEXT("Color"), C);
	}

	void SetEmissive(UMaterialInstanceDynamic* M, const FLinearColor& C, float Strength)
	{
		if (!M) return;
		M->SetVectorParameterValue(TEXT("Emissive"), C);
		M->SetScalarParameterValue(TEXT("EmissiveStrength"), Strength);
	}

	UStaticMeshComponent* AddMesh(AActor* Owner, USceneComponent* Parent, UStaticMesh* Mesh, const FVector& LocU,
		const FVector& ScaleU, const FRotator& RotU, UMaterialInterface* Mat, bool bCollide)
	{
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Owner);
		C->SetStaticMesh(Mesh);
		C->SetupAttachment(Parent ? Parent : Owner->GetRootComponent());
		C->SetRelativeLocation(LocU);
		C->SetRelativeRotation(RotU);
		C->SetRelativeScale3D(ScaleU);
		if (Mat)
		{
			C->SetMaterial(0, Mat);
		}
		if (bCollide)
		{
			C->SetCollisionProfileName(TEXT("BlockAll"));
		}
		else
		{
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			C->SetCanEverAffectNavigation(false);
		}
		C->RegisterComponent();
		Owner->AddInstanceComponent(C);
		return C;
	}

	UStaticMeshComponent* Box(AActor* Owner, USceneComponent* Parent, const FVector& SizeG, const FVector& PosG,
		UMaterialInterface* Mat, bool bCollide)
	{
		return AddMesh(Owner, Parent, CubeMesh(), G2U(PosG), BoxScale(SizeG), FRotator::ZeroRotator, Mat, bCollide);
	}

	UStaticMeshComponent* Cyl(AActor* Owner, USceneComponent* Parent, float RTop, float RBot, float H,
		const FVector& PosG, UMaterialInterface* Mat)
	{
		// The engine cylinder is 1 m wide and 1 m tall; tapered Godot cylinders use the mean radius.
		const float R = 0.5f * (RTop + RBot);
		return AddMesh(Owner, Parent, CylinderMesh(), G2U(PosG), FVector(2 * R, 2 * R, H), FRotator::ZeroRotator, Mat);
	}

	UStaticMeshComponent* Ball(AActor* Owner, USceneComponent* Parent, float R, const FVector& PosG,
		UMaterialInterface* Mat)
	{
		return AddMesh(Owner, Parent, SphereMesh(), G2U(PosG), FVector(2 * R), FRotator::ZeroRotator, Mat);
	}

	UStaticMeshComponent* Disc(AActor* Owner, USceneComponent* Parent, float R, const FVector& PosG,
		UMaterialInterface* Mat)
	{
		UStaticMeshComponent* C = Cyl(Owner, Parent, R, R, 0.05f, PosG, Mat);
		C->SetCastShadow(false);
		return C;
	}

	float LerpAngle(float From, float To, float W)
	{
		const float Diff = FMath::Fmod(To - From, UE_TWO_PI);
		const float Dist = FMath::Fmod(2.0f * Diff, UE_TWO_PI) - Diff;
		return From + Dist * W;
	}

	float RandN(float Mean, float Sd)
	{
		// Box-Muller
		const float U1 = FMath::Max(FMath::FRand(), 1e-7f);
		const float U2 = FMath::FRand();
		return Mean + Sd * FMath::Sqrt(-2.0f * FMath::Loge(U1)) * FMath::Cos(UE_TWO_PI * U2);
	}
}
