// -animgallery: a lit row of posed mannequins on the beach east of the village, for animation screenshot checks.
// Strikes repeat every 0.5 s with a lead, so a shot at a whole second always lands on the same stroke phase.
#include "BakunawaGame.h"
#include "KidAnim.h"
#include "Mannequin.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"

namespace
{
	struct FPoseSpec
	{
		const TCHAR* Name;
		float Speed;    // cm/s
		bool bAir;
		float Lead;     // seconds since the last strike at every whole second; < 0 = never strikes
	};
	const FPoseSpec POSES[] = {
		{ TEXT("contact"), 0.0f, false, 0.065f },
		{ TEXT("ready"), 0.0f, false, 0.42f },
		{ TEXT("mid-stroke"), 0.0f, false, 0.025f },
		{ TEXT("jog + contact"), 560.0f, false, 0.065f },
		{ TEXT("walk relaxed"), 200.0f, false, -1.0f },
		{ TEXT("idle relaxed"), 0.0f, false, -1.0f },
		{ TEXT("air"), 0.0f, true, 0.42f },
	};
	constexpr float GALLERY_X = 56.0f, GALLERY_STEP = 1.5f, GALLERY_Z = 3.0f;   // Godot metres
}

void ABakunawaGame::BuildAnimGallery()
{
	if (!bAnimGallery)
	{
		return;
	}
	const int32 N = UE_ARRAY_COUNT(POSES);
	for (int32 I = 0; I < N; ++I)
	{
		USkeletalMeshComponent* Sk = NewObject<USkeletalMeshComponent>(this);
		Sk->SetupAttachment(RootComponent);
		Sk->RegisterComponent();
		AddInstanceComponent(Sk);
		Mannequin::Dress(Sk, I % 2 == 1, 1.65f);
		Sk->SetWorldLocation(G2U(FVector(GALLERY_X + GALLERY_STEP * I, 0, GALLERY_Z)));
		Sk->SetWorldRotation(FRotator(0, -90.0, 0));   // facing the sea like a kid on the shore
		Sk->SetAnimInstanceClass(UKidAnim::StaticClass());
		Mannequin::Tint(Sk, this, FLinearColor::MakeFromHSV8(uint8(I * 36), 150, 220));
		TObjectPtr<UStaticMeshComponent> Pot, Spoon;
		KidPose::AddProps(Sk, Pot, Spoon);
		GalleryMeshes.Add(Sk);
		GalleryPh.Add(0.0);
	}
	UPointLightComponent* L = NewObject<UPointLightComponent>(this);
	L->SetupAttachment(RootComponent);
	L->RegisterComponent();
	AddInstanceComponent(L);
	L->SetWorldLocation(G2U(FVector(GALLERY_X + GALLERY_STEP * (N - 1) * 0.5f, 4.0, GALLERY_Z - 2.0)));
	L->SetIntensityUnits(ELightUnits::Candelas);
	L->SetIntensity(60.0f);
	L->SetAttenuationRadius(1600.0f);
}

void ABakunawaGame::TickAnimGallery()
{
	for (int32 I = 0; I < GalleryMeshes.Num(); ++I)
	{
		UKidAnim* A = Cast<UKidAnim>(GalleryMeshes[I]->GetAnimInstance());
		if (!A)
		{
			continue;
		}
		const FPoseSpec& S = POSES[I];
		FAnimDrive D;
		D.Speed = S.Speed;
		D.bAir = S.bAir;
		A->SetDrive(D);
		if (S.Lead >= 0.0f)
		{
			const double Ph = FMath::Fmod(Clock + S.Lead, 0.5);
			if (Ph < GalleryPh[I])
			{
				A->Strike(false);
			}
			GalleryPh[I] = Ph;
		}
	}
}
