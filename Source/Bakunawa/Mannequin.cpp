#include "Mannequin.h"
#include "Shapes.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"

namespace Mannequin
{
	template <typename T>
	static T* Cached(TObjectPtr<T>& Slot, const TCHAR* Path)
	{
		if (!Slot)
		{
			Slot = LoadObject<T>(nullptr, Path);
			if (Slot)
			{
				Slot->AddToRoot();   // shared by every kid and villager for the whole run
			}
			else
			{
				UE_LOG(LogTemp, Error, TEXT("Mannequin: missing %s"), Path);
			}
		}
		return Slot;
	}

	USkeletalMesh* Mesh(bool bQuinn)
	{
		static TObjectPtr<USkeletalMesh> Manny, Quinn;
		return bQuinn
			? Cached(Quinn, TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple.SKM_Quinn_Simple"))
			: Cached(Manny, TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"));
	}

	UClass* AnimClass()
	{
		static TObjectPtr<UClass> C;
		if (!C)
		{
			C = LoadClass<UAnimInstance>(nullptr, TEXT("/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed.ABP_Unarmed_C"));
			if (C)
			{
				C->AddToRoot();
			}
			else
			{
				UE_LOG(LogTemp, Error, TEXT("Mannequin: missing ABP_Unarmed"));
			}
		}
		return C;
	}

	UAnimSequence* Idle()
	{
		static TObjectPtr<UAnimSequence> A;
		return Cached(A, TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle.MM_Idle"));
	}

	UAnimSequence* Walk()
	{
		static TObjectPtr<UAnimSequence> A;
		return Cached(A, TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Walk/MF_Unarmed_Walk_Fwd.MF_Unarmed_Walk_Fwd"));
	}

	UAnimSequence* Fall()
	{
		static TObjectPtr<UAnimSequence> A;
		return Cached(A, TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Jump/MM_Fall_Loop.MM_Fall_Loop"));
	}

	UAnimSequence* Jog()
	{
		static TObjectPtr<UAnimSequence> A;
		return Cached(A, TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Jog/MF_Unarmed_Jog_Fwd.MF_Unarmed_Jog_Fwd"));
	}

	UAnimSequence* Bang()
	{
		static TObjectPtr<UAnimSequence> A;
		return Cached(A, TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Attack/MM_Attack_01.MM_Attack_01"));
	}

	void Dress(USkeletalMeshComponent* C, bool bQuinn, float HeightM)
	{
		C->SetSkeletalMesh(Mesh(bQuinn));
		C->SetRelativeRotation(FRotator(0.0, -90.0, 0.0));
		C->SetRelativeScale3D(FVector(HeightM * 100.0f / HEIGHT_CM));
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
	}

	void Tint(USkeletalMeshComponent* C, UObject* Outer, const FLinearColor& Col)
	{
		const int32 N = C->GetNumMaterials();
		for (int32 I = 0; I < N; ++I)
		{
			const FLinearColor Shade = I == 0 ? Col : Col * 0.6f;
			C->SetMaterial(I, Shapes::Lit(Outer, FLinearColor(Shade.R, Shade.G, Shade.B, 1.0f), 0.8f));
		}
	}
}
