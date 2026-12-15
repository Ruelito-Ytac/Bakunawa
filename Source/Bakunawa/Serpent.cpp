#include "Serpent.h"
#include "Shapes.h"
#include "Tune.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

ASerpent::ASerpent()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

static USceneComponent* AddNode(AActor* Owner, USceneComponent* Parent, const FVector& PosG)
{
	USceneComponent* C = NewObject<USceneComponent>(Owner);
	C->SetupAttachment(Parent ? Parent : Owner->GetRootComponent());
	C->SetRelativeLocation(G2U(PosG));
	C->RegisterComponent();
	Owner->AddInstanceComponent(C);
	return C;
}

void ASerpent::Setup(const FVector& MoonPosG)
{
	MoonPos = MoonPosG;
	// painterly: scales catch the red eclipse light on their rims
	BodyMat = Shapes::Lit(this, FLinearColor(0.40f, 0.46f, 0.50f), 0.45f, 0.25f);
	BodyMat->SetScalarParameterValue(TEXT("RimStrength"), 0.6f);
	BodyMat->SetVectorParameterValue(TEXT("RimColor"), FLinearColor(0.55f, 0.6f, 0.75f));

	for (int32 I = 0; I < N; ++I)
	{
		UStaticMeshComponent* S = Shapes::AddMesh(this, nullptr, Shapes::SphereMesh(), FVector::ZeroVector,
			FVector(2.0), FRotator::ZeroRotator, BodyMat);
		Segs.Add(S);
	}

	Head = AddNode(this, nullptr, FVector::ZeroVector);
	Shapes::Box(this, Head, FVector(6.5, 3.4, 11.0), FVector(0, 0.7, -5.0), BodyMat);     // skull
	Shapes::Box(this, Head, FVector(7.2, 1.0, 3.0), FVector(0, 2.4, -6.5), BodyMat);      // brow
	EyeMat = Shapes::Glow(this, FLinearColor(1.0f, 0.45f, 0.1f), 4.0f);
	for (float Sx : { -1.0f, 1.0f })
	{
		Shapes::Ball(this, Head, 0.55f, FVector(Sx * 3.0, 1.9, -7.6), EyeMat);
	}
	JawPivot = AddNode(this, Head, FVector(0, -1.0, -0.5));
	Shapes::Box(this, JawPivot, FVector(5.6, 1.2, 10.0), FVector(0, -0.6, -5.0), BodyMat);
	UMaterialInstanceDynamic* Mouth = Shapes::Glow(this, FLinearColor(0.6f, 0.05f, 0.05f), 1.5f);
	Shapes::SetColor(Mouth, FLinearColor(0.55f, 0.08f, 0.08f));
	Shapes::Box(this, JawPivot, FVector(4.6, 0.3, 8.5), FVector(0, 0.1, -4.8), Mouth);

	TongueMesh = Shapes::Box(this, nullptr, FVector(1.0, 0.6, 1.0), FVector::ZeroVector, Mouth);
	TongueMesh->SetVisibility(false);
}

void ASerpent::Tick(float Dt)
{
	Super::Tick(Dt);
	if (!Head)
	{
		return;
	}
	T += Dt;
	Flinch = MoveToward(Flinch, 0.0f, Dt * 2.0f);
	RoarT = FMath::Max(0.0f, RoarT - Dt);

	const float Dir = SideX <= 0.0f ? 1.0f : -1.0f;
	const float Hy = FMath::Lerp(-18.0f, 7.0f, Rise) + FMath::Sin(T * 1.3f) * 0.8f + Flinch * 3.5f;
	const FVector HeadPos(SideX, Hy, -42.0f + Flinch * 5.0f);
	HeadPosG = HeadPos;
	Head->SetWorldLocation(G2U(HeadPos));
	Head->SetWorldScale3D(FVector(1.8));
	TongueT = FMath::Max(0.0f, TongueT - Dt);
	FVector Target = MoonPos;
	if (RoarT > 0.0f)
	{
		Target = FVector(SideX, 6.0, 10.0);
	}
	if (TongueT > 0.0f)
	{
		Target = TongueTarget;
	}
	if (FVector::Dist(HeadPos, Target) > 1.0)
	{
		const FVector D = G2U(Target) - G2U(HeadPos);
		Head->SetWorldRotation(FRotationMatrix::MakeFromXZ(D, FVector::UpVector).Rotator());
	}
	float J = Jaw;
	if (RoarT > 0.0f || TongueT > 0.0f)
	{
		J = 1.0f;
	}
	if (Flinch > 0.2f)
	{
		J = 0.05f;
	}
	JawRotX = FMath::Lerp(JawRotX, -J * 0.85f, FMath::Min(1.0f, Dt * 10.0f));
	JawPivot->SetRelativeRotation(FRotator(FMath::RadiansToDegrees(JawRotX), 0, 0));

	const float Sink = 4.5f * (1.0f - Presence);
	const FVector Neck(SideX + Dir * 9.0f, -4.6f - Sink, HeadPos.Z + 12.0f);
	const FVector Ctrl(HeadPos.X + Dir * 1.0f, HeadPos.Y * 0.45f, HeadPos.Z + 7.0f);
	for (int32 I = 0; I < N; ++I)
	{
		const float S = float(I) / float(N - 1);
		FVector P;
		if (S < 0.3f)
		{
			const float U = S / 0.3f;
			P = FMath::Lerp(FMath::Lerp(HeadPos, Ctrl, U), FMath::Lerp(Ctrl, Neck, U), U);
		}
		else
		{
			const float U = (S - 0.3f) / 0.7f;
			P = FVector(Neck.X + Dir * U * 75.0f,
				-4.6f - Sink + 4.2f * FMath::Sin(U * 16.0f - T * 1.8f),
				Neck.Z - 4.0f - 16.0f * FMath::Sin(U * 2.6f));
		}
		Segs[I]->SetWorldLocation(G2U(P));
		Segs[I]->SetWorldScale3D(FVector(2.0f * FMath::Lerp(4.4f, 0.9f, S)));
	}

	if (TongueT > 0.0f)
	{
		const FVector MouthU = Head->GetComponentTransform().TransformPosition(G2U(FVector(0, -0.6, -9.0)));
		const FVector TargetU = G2U(TongueTarget);
		const double LenU = FVector::Dist(MouthU, TargetU);
		const bool bShow = LenU > 100.0;
		TongueMesh->SetVisibility(bShow);
		if (bShow)
		{
			TongueMesh->SetWorldLocation(FMath::Lerp(MouthU, TargetU, 0.5));
			TongueMesh->SetWorldRotation(FRotationMatrix::MakeFromXZ(TargetU - MouthU, FVector::UpVector).Rotator());
			TongueMesh->SetWorldScale3D(FVector(LenU / 100.0, 1.0, 0.6));
		}
	}
	else
	{
		TongueMesh->SetVisibility(false);
	}
}
