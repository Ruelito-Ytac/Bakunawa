#include "Kid.h"
#include "BakunawaGame.h"
#include "KidAnim.h"
#include "Mannequin.h"
#include "Shapes.h"
#include "Tune.h"
#include "HouseKit.h"
#include "VillageGeo.h"
#include "Shore.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"

static constexpr float HALF_H = Tune::KID_HEIGHT * 50.0f;   // capsule half height, cm
static constexpr float WALK_FRICTION = 8.0f;
static constexpr float WALK_BRAKING = 4000.0f;
static constexpr float KID_LOOK_M = 1.65f;    // mannequin height for a kid (capsule 1.6 m); slimmer than the spike's graybox, so not smaller

/** Godot Basis(UP, Yaw) * (X, 0, Z). */
static FVector RotY(const FVector& V, float Yaw)
{
	const float C = FMath::Cos(Yaw), S = FMath::Sin(Yaw);
	return FVector(V.X * C + V.Z * S, 0.0, -V.X * S + V.Z * C);
}

/** Godot-space direction -> Unreal unit direction. */
static FVector DirU(const FVector& G) { return G2U(G) / 100.0; }

AKid::AKid()
{
	PrimaryActorTick.bCanEverTick = true;
	AutoPossessAI = EAutoPossessAI::Disabled;
	AutoPossessPlayer = EAutoReceiveInput::Disabled;
	GetCapsuleComponent()->InitCapsuleSize(Tune::KID_RADIUS * 100.0f, HALF_H);
	bUseControllerRotationYaw = false;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* M = GetCharacterMovement();
	M->MaxWalkSpeed = Tune::SPEED * 100.0f;
	M->MaxAcceleration = 4000.0f;
	M->BrakingDecelerationWalking = WALK_BRAKING;
	M->GroundFriction = WALK_FRICTION;
	M->JumpZVelocity = Tune::JUMP * 100.0f;
	M->GravityScale = Tune::GRAVITY * 100.0f / 980.0f;
	M->AirControl = 1.0f;
	M->bOrientRotationToMovement = false;
	M->MaxFlySpeed = Tune::SWIM_SPEED * 100.0f;
	M->BrakingDecelerationFlying = 1500.0f;
	M->bRunPhysicsWithNoController = true;
	M->MaxStepHeight = 30.0f;

	Body = CreateDefaultSubobject<USceneComponent>(TEXT("Body"));
	Body->SetupAttachment(GetCapsuleComponent());
	Body->SetRelativeLocation(FVector(0, 0, -HALF_H));
	// the mannequin turns with Body (BodyYaw), feet on the capsule bottom
	GetMesh()->SetupAttachment(Body);
	GetMesh()->SetRelativeLocation(FVector::ZeroVector);
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AKid::Setup(ABakunawaGame* InGame, bool bInPlayer, const FString& InName, const FLinearColor& InColor)
{
	Game = InGame;
	bPlayer = bInPlayer;
	KidName = InName;
	Color = InColor;

	// UE mannequin in the kid's colour (Ana is Quinn), animated natively (UKidAnim): a pot in the left hand,
	// a spoon in the right that strikes it on every hit
	USkeletalMeshComponent* Sk = GetMesh();
	Mannequin::Dress(Sk, InName == TEXT("Ana"), KID_LOOK_M);
	Sk->SetAnimInstanceClass(UKidAnim::StaticClass());
	Mannequin::Tint(Sk, this, Color);
	KidPose::AddProps(Sk, Pot, Spoon);

	if (bPlayer)
	{
		Arm = NewObject<USpringArmComponent>(this, TEXT("Arm"));
		Arm->SetupAttachment(GetCapsuleComponent());
		Arm->SetUsingAbsoluteRotation(true);
		Arm->SetRelativeLocation(FVector(0, 0, -HALF_H + 220.0f));
		Arm->TargetArmLength = 750.0f;
		Arm->ProbeSize = 30.0f;
		Arm->ProbeChannel = ECC_Camera;
		Arm->bDoCollisionTest = true;
		Arm->bEnableCameraLag = false;
		Arm->RegisterComponent();
		AddInstanceComponent(Arm);
		Camera = NewObject<UCameraComponent>(this, TEXT("Camera"));
		Camera->SetupAttachment(Arm, USpringArmComponent::SocketName);
		Camera->SetFieldOfView(100.0f);   // ~70 deg vertical at 16:9, like the spike's Camera3D
		Camera->RegisterComponent();
		AddInstanceComponent(Camera);
	}
	ApplyCollisionForRole();
}

void AKid::ApplyCollisionForRole()
{
	UCapsuleComponent* Cap = GetCapsuleComponent();
	Cap->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);          // kids pass through each other
	Cap->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	// house walls (ECC_Destructible) block you; bots and the auto-player walk through them (spike shortcut)
	Cap->SetCollisionResponseToChannel(ECC_Destructible, (bPlayer && !bAuto) ? ECR_Block : ECR_Ignore);
}

FVector AKid::GPos() const
{
	return U2G(GetActorLocation() - FVector(0, 0, HALF_H));
}

void AKid::SetGPos(const FVector& G)
{
	SetActorLocation(G2U(G) + FVector(0, 0, HALF_H), false, nullptr, ETeleportType::TeleportPhysics);
}

void AKid::SetBodyYaw(float Yaw)
{
	BodyYaw = Yaw;
	Body->SetRelativeRotation(FRotator(0, GYawToUYaw(Yaw), 0));
}

void AKid::TryHit(double TJudged)
{
	if (SwimT >= 0.0f || Hurt.bOn || !Game || Game->bOver)
	{
		return;
	}
	if (Game->Clock < LockUntil)
	{
		return;
	}
	if (UKidAnim* A = Cast<UKidAnim>(GetMesh()->GetAnimInstance()))
	{
		A->Strike(false);
	}
	Game->KidAction(this, TJudged);
}

void AKid::PlayPot()
{
	const float Pitch = FMath::FRandRange(0.94f, 1.06f) * (bPlayer ? 1.0f : FMath::FRandRange(0.85f, 1.2f));
	Game->PlayPot(this, Pitch);
}

void AKid::OnBeat(double NextBeatT)
{
	// Bots decide on each beat whether to hit on the next one.
	if (bPlayer && !bAuto)
	{
		return;
	}
	if (SwimT >= 0.0f || KnockT > 0.0f || Hurt.bOn || Game->bOver)
	{
		return;
	}
	if (!Game->BotsShouldHit(this))
	{
		return;
	}
	if (FMath::FRand() < PHit)
	{
		Planned.Add(NextBeatT + Shapes::RandN(0.0f, TimingSd));
	}
}

void AKid::Knock(const FVector& VelG)
{
	UCharacterMovementComponent* M = GetCharacterMovement();
	// the spike keeps the knock velocity for the whole second: no friction while knocked
	M->GroundFriction = 0.0f;
	M->BrakingDecelerationWalking = 0.0f;
	LaunchCharacter(G2U(VelG), true, true);
	KnockT = 1.0f;
}

void AKid::PullOut()
{
	SwimT = -1.0f;
	KnockT = 0.0f;
	SetGPos(VillageGeo::ClimbPoint(GPos()));
	UCharacterMovementComponent* M = GetCharacterMovement();
	M->Velocity = FVector::ZeroVector;
	M->GroundFriction = WALK_FRICTION;
	M->BrakingDecelerationWalking = WALK_BRAKING;
	M->SetMovementMode(MOVE_Walking);
}

void AKid::FlingTo(const FVector& P)
{
	SetGPos(FVector(P.X, Tune::SEA_Y - 1.0, P.Z));
	UCharacterMovementComponent* M = GetCharacterMovement();
	M->Velocity = FVector::ZeroVector;
	M->SetMovementMode(MOVE_Flying);
	KnockT = 0.0f;
	SwimT = 0.0f;
	Hurt = Village::FInjury();   // the sea ends an injury, a tongue's throw too (final review: hurt while swimming)
	Planned.Empty();
	Game->SplashAt(GPos());
}

void AKid::Tick(float Dt)
{
	Super::Tick(Dt);
	if (!Game)
	{
		return;
	}
	while (Planned.Num() > 0 && Game->Clock >= Planned[0])
	{
		const double T = Planned[0];
		Planned.RemoveAt(0);
		TryHit(T);
	}
	if (bPlayer && Arm)
	{
		if (bAuto && Game->bCamFollow)
		{
			CamYaw = Shapes::LerpAngle(CamYaw, BodyYaw, FMath::Min(1.0f, Dt * 1.5f));
		}
		Arm->SetWorldRotation(FRotator(FMath::RadiansToDegrees(CamPitch), GYawToUYaw(CamYaw), 0));
	}
	if (SwimT >= 0.0f)
	{
		TickSwim(Dt);
	}
	else
	{
		TickWalk(Dt);
	}
	bJumpPressed = false;
	DriveAnim();
}

void AKid::DriveAnim()
{
	UKidAnim* A = Cast<UKidAnim>(GetMesh()->GetAnimInstance());
	if (!A)
	{
		return;
	}
	const UCharacterMovementComponent* M = GetCharacterMovement();
	FAnimDrive D;
	D.Speed = float(FVector(M->Velocity.X, M->Velocity.Y, 0.0).Size());
	D.bSwim = SwimT >= 0.0f;
	D.bAir = !D.bSwim && !M->IsMovingOnGround();
	D.bKnock = KnockT > 0.0f;
	D.bHurt = Hurt.bOn && KnockT <= 0.0f;
	D.bCheer = Game->State == EMatchState::Spit && !Hurt.bOn;
	D.Hold = EAnimHold::Pot;
	A->SetDrive(D);
}

void AKid::TickSwim(float Dt)
{
	SwimT += Dt;
	FVector Sw = FVector::ZeroVector;
	const FVector P = GPos();
	if (bPlayer && !bAuto)
	{
		Sw = RotY(FVector(MoveInput.X, 0, -MoveInput.Y), CamYaw);
	}
	else if (!bWaitForHelp)
	{
		FVector D = VillageGeo::ClimbPoint(P) - P;
		D.Y = 0.0;
		if (D.Size() > 1.4)
		{
			Sw = D.GetSafeNormal();
		}
	}
	UCharacterMovementComponent* M = GetCharacterMovement();
	if (M->MovementMode != MOVE_Flying)
	{
		M->SetMovementMode(MOVE_Flying);
	}
	M->Velocity = DirU(FVector(Sw.X, 0, Sw.Z)) * Tune::SWIM_SPEED * 100.0;
	// hold the swimmer at the surface: body under water, head out
	FVector L = GetActorLocation();
	L.Z = (Tune::SEA_Y - 1.0f) * 100.0f + HALF_H;
	SetActorLocation(L);
	if (Sw.Size() > 0.1)
	{
		SetBodyYaw(Shapes::LerpAngle(BodyYaw, FMath::Atan2(-Sw.X, -Sw.Z), FMath::Min(1.0f, Dt * 8.0f)));
	}
	const bool bAtEdge = VillageGeo::AtEdge(GPos());
	if (!bWaitForHelp && (SwimT >= SwimLimit || (bAtEdge && SwimT >= Tune::SELF_CLIMB)))
	{
		PullOut();
	}
}

void AKid::TickWalk(float Dt)
{
	FVector Want = FVector::ZeroVector;
	UCharacterMovementComponent* M = GetCharacterMovement();
	if (KnockT > 0.0f)
	{
		KnockT -= Dt;
		if (KnockT <= 0.0f)
		{
			M->GroundFriction = WALK_FRICTION;
			M->BrakingDecelerationWalking = WALK_BRAKING;
		}
	}
	else if ((Game->bOver && !bPlayer) || Hurt.bOn)
	{
		Want = FVector::ZeroVector;   // the end, or down hurt: stay put
	}
	else if (bPlayer && !bAuto)
	{
		Want = RotY(FVector(MoveInput.X, 0, -MoveInput.Y), CamYaw);
		if (Want.Size() > 1.0)
		{
			Want.Normalize();
		}
		if (bJumpPressed && M->IsMovingOnGround())
		{
			Jump();
		}
	}
	else
	{
		Want = Brain();
	}

	if (KnockT <= 0.0f && Want.Size() > 0.001)
	{
		AddMovementInput(DirU(Want), Want.Size());
	}

	if (Want.Size() > 0.1)
	{
		SetBodyYaw(Shapes::LerpAngle(BodyYaw, FMath::Atan2(-Want.X, -Want.Z), FMath::Min(1.0f, Dt * 12.0f)));
	}
	else if (!bPlayer)
	{
		const FVector To = FVector(0, 0, -42) - GPos();
		SetBodyYaw(Shapes::LerpAngle(BodyYaw, FMath::Atan2(-To.X, -To.Z), FMath::Min(1.0f, Dt * 4.0f)));
	}

	if (GPos().Y < Tune::SEA_Y + 0.15f)
	{
		SwimT = 0.0f;
		Planned.Empty();
		Hurt = Village::FInjury();   // knocked into the sea: swimming out is the trouble, not an injury on top
		M->Velocity = FVector::ZeroVector;
		M->SetMovementMode(MOVE_Flying);
		SetGPos(Shore::SwimEntry(GPos()));   // slid down the bank: start swimming clear of it
		Game->SplashAt(GPos());
		if (bPlayer && !bAuto)
		{
			Game->Banner(TEXT("SPLASH! Swim to the shore — a friend can pull you out"), FLinearColor(0.5f, 0.8f, 1.0f));
		}
	}
}

FVector AKid::Brain() const
{
	FVector Target = Game->BotTarget(this);
	if (TOptional<FVector> Esc = Game->EscapePoint(this))
	{
		Target = *Esc;
	}
	Target = HouseKit::OutOf(Target, 0.6f);   // an escape point on a house: just outside it, not against its wall
	const FVector P = GPos();
	const FVector Way = VillageGeo::Waypoint(P, Target);
	const FVector Wp = HouseKit::Detour(P, Way, 0.6f);   // round the houses
	FVector D = Wp - P;
	D.Y = 0.0;
	const double L = D.Size();
	if (!Wp.Equals(Way))
	{
		// a corner on the way round a house: full speed through it (stopping short of a corner would stall here)
		return L > 1e-4 ? D / L : FVector::ZeroVector;
	}
	if (L < 0.35)
	{
		return FVector::ZeroVector;
	}
	return D / L * (L > 1.0 ? 1.0 : L);
}
