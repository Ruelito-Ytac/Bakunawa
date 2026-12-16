#include "Serpent.h"
#include "Look.h"
#include "Tune.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	FVector G2UDir(const FVector& G) { return FVector(-G.Z, G.X, G.Y); }

	FQuat FrameQ(const FVector& X, const FVector& Z) { return FRotationMatrix::MakeFromXZ(X, Z).ToQuat(); }

	float Smooth01(float X)
	{
		X = FMath::Clamp(X, 0.0f, 1.0f);
		return X * X * (3.0f - 2.0f * X);
	}

	constexpr float TURN_RATE = 2.2f;      // rad/s: moon to village (~170 deg, round by its side) in 1.3 s, inside the roar's and the tongue's telegraphs
	constexpr float JAW_MAX = 0.75f;       // rad, wide open
	constexpr float LOOK_DOWN = 0.26f;     // rad (15 deg): the lowest the head nods
	constexpr float TONGUE_FORK = 1.31f;   // mesh units: the fork's length (Tools/serpent_rig.py report, T2 to T3)
	const FLinearColor HIT_RIM(1.0f, 0.6f, 0.25f);   // a drum wave landing: the scales' rims flash warm gold...
	constexpr float HIT_RIM_K = 1.5f;                 // ...this bright (the rest rim is 0.25; 3 washed the whole body white)
	constexpr float JAW_TONGUE = 0.55f;    // of JAW_MAX: open enough to shoot the tongue, not a roar
	constexpr float TONGUE_SHOT = 0.45f;   // s (BakunawaGame_Hazards sets TongueT to this)
}

ASerpent::ASerpent()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ASerpent::Setup(const FVector& MoonPosG)
{
	MoonPos = MoonPosG;
	FwdG = (MoonPos - JointG).GetSafeNormal();
	USkeletalMesh* Mesh = LoadObject<USkeletalMesh>(nullptr, Look::SerpentMesh);
	if (!Mesh)
	{
		UE_LOG(LogTemp, Error, TEXT("Serpent: no %s (Tools/run.ps1 -MakeAssets -Only serpent)"), Look::SerpentMesh);
		return;
	}
	const FReferenceSkeleton& Ref = Mesh->GetRefSkeleton();
	const TArray<FTransform>& Local = Ref.GetRefBonePose();
	const int32 NB = Local.Num();
	RestCS.SetNum(NB);
	Parent.SetNum(NB);
	for (int32 I = 0; I < NB; ++I)
	{
		Parent[I] = Ref.GetParentIndex(I);
		RestCS[I] = Parent[I] >= 0 ? Local[I] * RestCS[Parent[I]] : Local[I];
	}
	for (int32 I = 0; I < SerpentPose::SPINE_N; ++I)
	{
		Spine.Add(Ref.FindBoneIndex(FName(*FString::Printf(TEXT("spine_%02d"), I))));
	}
	HeadBone = Ref.FindBoneIndex(TEXT("head"));
	JawBone = Ref.FindBoneIndex(TEXT("jaw"));
	for (int32 I = 0; I < 3; ++I)
	{
		TongueBone[I] = Ref.FindBoneIndex(FName(*FString::Printf(TEXT("tongue_%d"), I)));
	}
	if (Spine.Contains(INDEX_NONE) || HeadBone == INDEX_NONE || JawBone == INDEX_NONE || TongueBone[0] == INDEX_NONE
		|| TongueBone[1] == INDEX_NONE || TongueBone[2] == INDEX_NONE)
	{
		UE_LOG(LogTemp, Error, TEXT("Serpent: %s lacks the serpent_rig.py bones"), Look::SerpentMesh);
		return;
	}
	// each spine bone's rest frame: along the body toward the tail, the back up (the model lies along X, Z up)
	for (int32 I = 0; I < Spine.Num(); ++I)
	{
		const int32 A = FMath::Min(I, Spine.Num() - 2);
		const FVector Tan = (RestCS[Spine[A + 1]].GetLocation() - RestCS[Spine[A]].GetLocation()).GetSafeNormal();
		RestQ.Add(FrameQ(Tan, FVector::UpVector));
	}
	// the mesh's scale: its rest spine against the body's length in the game
	const double RestSpan = FVector::Dist(RestCS[Spine[0]].GetLocation(), RestCS[Spine.Last()].GetLocation());
	MeshScale = SerpentPose::BodyLen() * 100.0 * double(SerpentPose::SPINE_N - 1) / SerpentPose::SPINE_N / RestSpan;
	BoneS = SerpentPose::DefaultBoneS();
	// the axis tongue_1 stretches along: where tongue_2 sits in its frame
	const FVector Ax = Local[TongueBone[2]].GetLocation().GetAbs();
	TongueAxis = Ax.X >= Ax.Y && Ax.X >= Ax.Z ? 0 : (Ax.Y >= Ax.Z ? 1 : 2);
	ForkLocal = FVector::ZeroVector;
	ForkLocal[TongueAxis] = FMath::Sign(Local[TongueBone[2]].GetLocation()[TongueAxis]) * TONGUE_FORK;   // bones run along +axis

	Body = NewObject<UPoseableMeshComponent>(this, TEXT("Body"));
	Body->SetupAttachment(RootComponent);
	Body->SetSkinnedAssetAndUpdate(Mesh);
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Body->SetWorldScale3D(FVector(MeshScale));
	Body->SetBoundsScale(5.0f);   // the rest pose's box (a straight 150 m body) doesn't hold the coils and the tail
	Body->RegisterComponent();
	AddInstanceComponent(Body);
	// its own material, whatever the mesh's slot holds (the FBX import finishes after make_assets sets the slot)
	UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, Look::SerpentMat);
	if (!Mat)
	{
		UE_LOG(LogTemp, Error, TEXT("Serpent: no %s"), Look::SerpentMat);
	}
	BodyMat = UMaterialInstanceDynamic::Create(Mat ? Mat : Body->GetMaterial(0), this);
	Body->SetMaterial(0, BodyMat);
	BodyMat->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("RimColor")), RimRest);
	BodyMat->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("RimStrength")), RimRestK);
	UE_LOG(LogTemp, Display, TEXT("Serpent: %d bones, mesh scale %.1f, tongue axis %d"), NB, MeshScale, TongueAxis);
}

FVector ASerpent::HeadG() const
{
	return JointG + FwdG * (SerpentPose::HeadLen() * 0.55f);
}

SerpentPose::FIn ASerpent::Input() const
{
	SerpentPose::FIn In;
	In.Joint = JointG;
	In.Fwd = FwdG;
	In.Presence = Presence;
	In.T = T;
	In.RippleAge = RippleAge;
	In.bSlam = SlamAge >= 0.0f && Plan.bValid;
	In.Slam = Plan;
	In.SlamAge = FMath::Max(0.0f, SlamAge);
	return In;
}

FVector ASerpent::StartSlam(const FVector& TargetG)
{
	const double T0 = FPlatformTime::Seconds();
	const SerpentPose::FIn In = Input();
	Plan = SerpentPose::PlanSlam(In, TargetG);
	if (!Plan.bValid)
	{
		Plan = SerpentPose::PlanSlam(In, SerpentPose::Reachable(In, TargetG));
	}
	UE_LOG(LogTemp, Display, TEXT("Serpent: slam plan at (%.1f, %.1f) took %.1f ms"), TargetG.X, TargetG.Z,
		(FPlatformTime::Seconds() - T0) * 1000.0);
	SlamAge = 0.0f;
	return Plan.bValid ? Plan.Target : FVector(TargetG.X, 0, TargetG.Z);
}

void ASerpent::Tick(float Dt)
{
	Super::Tick(Dt);
	if (!Body)
	{
		return;
	}
	T += Dt;
	// a drum wave landed (the game kicked Flinch up since the last tick): the scales flash warm for an instant, at
	// most every HIT_GAP (the drums land many times a second)
	if (Flinch > FlinchAfter + 1e-4f && SerpentPose::HitFlashes(HitAge))
	{
		HitAge = 0.0f;
	}
	else if (HitAge >= 0.0f)
	{
		HitAge += Dt;
	}
	const float Glow = SerpentPose::HitGlow(HitAge);
	if (BodyMat && (Glow > 0.0f || bHitGlowing))
	{
		BodyMat->SetVectorParameterValue(TEXT("RimColor"), FMath::Lerp(RimRest, HIT_RIM, Glow));
		BodyMat->SetScalarParameterValue(TEXT("RimStrength"), FMath::Lerp(RimRestK, HIT_RIM_K, Glow));
		bHitGlowing = Glow > 0.0f;
	}
	Flinch = MoveToward(Flinch, 0.0f, Dt * 2.0f);
	FlinchAfter = Flinch;
	RoarT = FMath::Max(0.0f, RoarT - Dt);
	AimT = FMath::Max(0.0f, AimT - Dt);
	TongueT = FMath::Max(0.0f, TongueT - Dt);
	if (Flinch > LastFlinch + 0.05f)
	{
		RippleAge = 0.0f;   // hit by the drums: a ripple runs from the head to the tail
	}
	else if (RippleAge >= 0.0f)
	{
		RippleAge = RippleAge + Dt > 3.0f ? -1.0f : RippleAge + Dt;
	}
	LastFlinch = Flinch;
	if (SlamAge >= 0.0f)
	{
		SlamAge += Dt;
		if (SlamAge >= SerpentPose::SLAM_END)
		{
			SlamAge = -1.0f;
		}
	}

	// the head: reared, swaying and bobbing, leaning in to roar or to aim the tongue, snapping back when the drums hit it
	const float WantLunge = RoarT > 0.0f ? 1.0f : (AimT > 0.0f || TongueT > 0.0f ? 0.6f : 0.0f);
	Lunge = MoveToward(Lunge, WantLunge, Dt * (WantLunge > Lunge ? 1.6f : 0.8f));
	const float L = Smooth01(Lunge);
	JointG = SerpentPose::HeadJoint(Rise, T, L, Flinch);
	FVector Look = MoonPos;
	if (RoarT > 0.0f)
	{
		Look = FVector(0.0, 6.0, 10.0);
	}
	if (AimT > 0.0f || TongueT > 0.0f)
	{
		Look = TongueTarget;
	}
	// it looks no lower than LOOK_DOWN: the head is 28 m long, so a steeper nod at a kid by the shore would bring its
	// open jaw down to the sea; the tongue aims the rest of the way down
	FVector LookDir = (Look - JointG).GetSafeNormal();
	if (LookDir.Y < -FMath::Sin(LOOK_DOWN))
	{
		const FVector Flat = FVector(LookDir.X, 0.0, LookDir.Z).GetSafeNormal();
		LookDir = Flat * FMath::Cos(LOOK_DOWN) - FVector(0.0, FMath::Sin(LOOK_DOWN), 0.0);
	}
	FwdG = SerpentPose::TurnToward(FwdG, LookDir, TURN_RATE * (Flinch > 0.2f ? 2.0f : 1.0f), Dt);

	float J = Jaw;
	if (RoarT > 0.0f)
	{
		J = 1.0f;
	}
	else if (TongueT > 0.0f || AimT > 0.0f)
	{
		J = FMath::Max(J, TongueT > 0.0f ? JAW_TONGUE : 0.35f);
	}
	if (Flinch > 0.2f)
	{
		J = 0.05f;
	}
	JawAngle = FMath::Lerp(JawAngle, J * JAW_MAX, FMath::Min(1.0f, Dt * 10.0f));

	// the tongue: out and flicking at the kid while aiming, then shot (out fast, back slower), then back in the jaw
	if (TongueT > 0.0f)
	{
		const float U = 1.0f - TongueT / TONGUE_SHOT;
		TongueOut = 0.2f + 0.8f * (U < 0.35f ? Smooth01(U / 0.35f) : 1.0f - Smooth01((U - 0.35f) / 0.65f));
	}
	else
	{
		// only once the head faces the kid: a tongue out while the head still swings round would cut through its jaw
		const bool bFacing = (FwdG | (TongueTarget - HeadG()).GetSafeNormal()) > 0.7;   // within 45 deg
		const float Want = AimT > 0.0f && bFacing ? 0.2f + 0.08f * FMath::Square(FMath::Sin(T * 16.0f)) : 0.0f;
		TongueOut = MoveToward(TongueOut, Want, Dt * 1.5f);
	}

	const bool bShown = Rise > 0.001f || Presence > 0.001f || SlamAge >= 0.0f;
	Body->SetVisibility(bShown);
	if (bShown)
	{
		PoseBones();
	}
}

void ASerpent::PoseBones()
{
	SerpentPose::FOut Out;
	SerpentPose::Pose(BoneS, Input(), Out);
	const double Inv = 1.0 / MeshScale;
	TArray<FTransform> CS = RestCS;
	for (int32 I = 0; I < Spine.Num(); ++I)
	{
		const FQuat D = FrameQ(G2UDir(Out.Tan[I]), G2UDir(Out.Up[I])) * RestQ[I].Inverse();
		const FTransform& R = RestCS[Spine[I]];
		CS[Spine[I]] = FTransform(D * R.GetRotation(), G2U(Out.P[I]) * Inv, R.GetScale3D());
	}

	// the skull: along Fwd, its crown on the neck's back; the head, jaw and tongue move with it from their rest
	const FVector F = G2UDir(FwdG).GetSafeNormal();
	FVector Up = G2UDir(Out.Up[0]);
	Up = (Up - F * (Up | F)).GetSafeNormal();
	if (Up.IsNearlyZero())
	{
		Up = FVector::UpVector;
	}
	const FTransform SkullRest(RestQ[0], RestCS[Spine[0]].GetLocation());
	const FTransform SkullNow(FrameQ(-F, Up), G2U(Out.P[0]) * Inv);
	const FTransform DSkull = SkullRest.Inverse() * SkullNow;
	CS[HeadBone] = RestCS[HeadBone] * DSkull;

	// the jaw opens about its hinge, down away from the crown
	const FVector F0 = -RestQ[0].GetAxisX(), U0 = RestQ[0].GetAxisZ();
	const float A = JawAngle;
	const FQuat Open = FrameQ(F0 * FMath::Cos(A) - U0 * FMath::Sin(A), U0 * FMath::Cos(A) + F0 * FMath::Sin(A)) * FrameQ(F0, U0).Inverse();
	const FTransform& JR = RestCS[JawBone];
	CS[JawBone] = FTransform(Open * JR.GetRotation(), JR.GetLocation(), JR.GetScale3D()) * DSkull;

	// the tongue rides in the jaw; it shoots out at its target (the middle stretches, the fork keeps its size) or
	// flicks while aiming
	const FTransform DJaw = RestCS[JawBone].Inverse() * CS[JawBone];
	FTransform Tg[3];
	for (int32 K = 0; K < 3; ++K)
	{
		Tg[K] = RestCS[TongueBone[K]] * DJaw;
	}
	SerpentPose::ShootTongue(Tg, ForkLocal, G2U(TongueTarget) * Inv, TongueAxis, TongueOut);
	for (int32 K = 0; K < 3; ++K)
	{
		CS[TongueBone[K]] = Tg[K];
	}
	TArray<FTransform>& Local = Body->BoneSpaceTransforms;
	for (int32 I = 0; I < CS.Num() && I < Local.Num(); ++I)
	{
		Local[I] = Parent[I] >= 0 ? CS[I].GetRelativeTransform(CS[Parent[I]]) : CS[I];
	}
	Body->MarkRefreshTransformDirty();
}
