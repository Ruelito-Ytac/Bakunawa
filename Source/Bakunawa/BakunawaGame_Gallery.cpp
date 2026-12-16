// -animgallery: a lit row of posed mannequins on the beach east of the village, for animation screenshot checks.
// Strikes repeat every 0.5 s with a lead, so a shot at a whole second always lands on the same stroke phase.
#include "BakunawaGame.h"
#include "KidAnim.h"
#include "Look.h"
#include "Mannequin.h"
#include "Serpent.h"
#include "Tune.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"

namespace
{
	struct FPoseSpec
	{
		const TCHAR* Name;
		float Speed;    // cm/s
		bool bAir, bSwim, bKnock, bCheer, bCower;
		EAnimHold Hold;
		float Lead;     // seconds since the last strike at every whole second; < 0 = never strikes
	};
	const FPoseSpec POSES[] = {
		{ TEXT("contact"), 0.0f, false, false, false, false, false, EAnimHold::Pot, 0.065f },
		{ TEXT("ready"), 0.0f, false, false, false, false, false, EAnimHold::Pot, 0.42f },
		{ TEXT("jog + contact"), 560.0f, false, false, false, false, false, EAnimHold::Pot, 0.065f },
		{ TEXT("swim"), 0.0f, false, true, false, false, false, EAnimHold::Pot, -1.0f },
		{ TEXT("knocked"), 0.0f, true, false, true, false, false, EAnimHold::Pot, -1.0f },
		{ TEXT("cheer"), 0.0f, false, false, false, true, false, EAnimHold::Pot, 0.17f },
		{ TEXT("cower"), 0.0f, false, false, false, false, true, EAnimHold::Pot, -1.0f },
		{ TEXT("flee"), 700.0f, false, false, false, false, true, EAnimHold::Pot, -1.0f },
		{ TEXT("drum"), 0.0f, false, false, false, false, false, EAnimHold::Drum, 0.065f },
	};
	constexpr float GALLERY_X = 54.0f, GALLERY_STEP = 1.6f, GALLERY_Z = 3.0f;   // Godot metres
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
		// the swimmer at a swimming kid's depth (feet 1 m under the surface) just off the beach
		Sk->SetWorldLocation(G2U(POSES[I].bSwim ? FVector(GALLERY_X + GALLERY_STEP * I, Tune::SEA_Y - 1.0, -1.6)
			: FVector(GALLERY_X + GALLERY_STEP * I, 0, GALLERY_Z)));
		Sk->SetWorldRotation(FRotator(0, -90.0, 0));   // facing the sea like a kid on the shore
		Sk->SetAnimInstanceClass(UKidAnim::StaticClass());
		Mannequin::Tint(Sk, this, FLinearColor::MakeFromHSV8(uint8(I * 36), 150, 220));
		if (POSES[I].Hold == EAnimHold::Pot)
		{
			TObjectPtr<UStaticMeshComponent> Pot, Spoon;
			KidPose::AddProps(Sk, Pot, Spoon);
		}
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
		D.bSwim = S.bSwim;
		D.bKnock = S.bKnock;
		D.bCheer = S.bCheer;
		D.bCower = S.bCower;
		D.Hold = S.Hold;
		A->SetDrive(D);
		if (S.Lead >= 0.0f)
		{
			const double Ph = FMath::Fmod(Clock + S.Lead, 0.5);
			if (Ph < GalleryPh[I])
			{
				A->Strike(int32((Clock + S.Lead) / 0.5) % 4 == 0);   // every 4th an accent (both hands on the drum)
			}
			GalleryPh[I] = Ph;
		}
	}
}

void ABakunawaGame::BuildMeshGallery()
{
	TArray<FString> Paths;
	MeshGallery.ParseIntoArray(Paths, TEXT(","));
	for (int32 Row = 0; Row < Paths.Num(); ++Row)
	{
		FString Path = Paths[Row];   // a Look name (Look::Named) or a /Game path
		for (const Look::FNamed& N : Look::Named)
		{
			if (Path == N.Name)
			{
				Path = N.Path;
			}
		}
		UStaticMesh* Mesh = Look::Get<UStaticMesh>(*Path);
		if (!Mesh)
		{
			UE_LOG(LogBakunawa, Warning, TEXT("meshgallery: missing %s"), *Paths[Row]);
			continue;
		}
		const FString Short = Paths[Row].StartsWith(TEXT("/")) ? FPaths::GetBaseFilename(Path) : Paths[Row];
		for (int32 K = 0; K < 4; ++K)
		{
			const FVector P(80.0f + 16.0f * K, 0.0f, 10.0f + 24.0f * Row);
			UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
			C->SetupAttachment(RootComponent);
			C->SetStaticMesh(Mesh);
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			C->RegisterComponent();
			AddInstanceComponent(C);
			C->SetWorldLocationAndRotation(G2U(P), FRotator(0, 90.0f * K, 0));
			AddLabel(FString::Printf(TEXT("%s yaw %d"), *Short, 90 * K), P + FVector(0, 1.0, -7.0), FLinearColor::Yellow, 90, true, ELabelStyle::Plain);
		}
	}
}

void ABakunawaGame::TickSerpentGallery(float Dt)
{
	if (!bSerpentGallery || State != EMatchState::Bite || !Serpent)
	{
		return;
	}
	SlamTimer = RoarTimer = TongueTimer = 1e9;
	const double Prev = SerpentGalleryT;
	if (Prev < 0.0)
	{
		SerpentGalleryT = 0.0;
		UE_LOG(LogTemp, Display, TEXT("SerpentGallery: start at clock %.3f"), Clock);
		return;
	}
	SerpentGalleryT += Dt;
	auto At = [&](double S) { return Prev < S && SerpentGalleryT >= S; };
	if (At(1.0))
	{
		SlamAt(FVector(-31, 0, 8));    // a front house, left
	}
	if (At(7.0))
	{
		SlamAt(FVector(-5, 0, 27));    // behind the front row: down from above
	}
	if (At(13.0))
	{
		SlamAt(FVector(32, 0, 21));    // right, between the rows
	}
	if (At(19.0))
	{
		Roar();
	}
	if (At(24.0))
	{
		Tongue();
	}
	if (At(29.0))
	{
		Serpent->Flinch = 1.0f;
	}
	if (At(32.0))
	{
		SlamAt(Tune::BELL_POS);
	}
	// the tongue alone at the village's edges (no hazard): near shore, far corners, the back row; 3 s each, aimed
	// for 1.5 s then shot
	const FVector TongueSpots[5] = { FVector(0, 1, 0), FVector(-40, 1, 4), FVector(40, 1, 4), FVector(-30, 1, 34), FVector(28, 1, 34) };
	for (int32 I = 0; I < 5; ++I)
	{
		const double S0 = 38.0 + 3.0 * I;
		if (SerpentGalleryT >= S0 && SerpentGalleryT < S0 + 1.5)
		{
			Serpent->TongueTarget = TongueSpots[I];
			Serpent->AimT = 0.2f;
		}
		if (At(S0 + 1.5))
		{
			Serpent->TongueTarget = TongueSpots[I];
			Serpent->TongueT = 0.45f;
		}
	}
}
