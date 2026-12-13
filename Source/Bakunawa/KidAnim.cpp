#include "KidAnim.h"
#include "Look.h"
#include "Mannequin.h"
#include "Shapes.h"
#include "AnimationRuntime.h"
#include "BonePose.h"
#include "TwoBoneIK.h"
#include "Animation/AnimationPoseData.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"

namespace
{
	// clip facts at mesh scale 1, measured from the root track and the planted foot
	constexpr float WALK_CM_S = 300.0f;
	constexpr float WALK_CYCLE = 0.75f;   // seconds per gait cycle (left foot down at 0); the clip holds two
	constexpr float JOG_CM_S = 600.0f;
	constexpr float JOG_CYCLE = 0.589f;   // the clip holds three
	constexpr float ENGAGED_FOR = 2.5f;   // seconds the spoon stays up after a strike

	// props (mesh units: pot 58 cm wide with lugs on +-Y near the rim; spoon 26 cm, bowl at its pivot, handle along -Y)
	constexpr float POT_SCALE = 0.5f;
	constexpr float SPOON_SCALE = 1.75f;   // a big serving spoon: it has to read from the camera
	const FVector POT_LUG(0.0, 29.0, 30.0);      // the lug the left hand grips, pot space
	constexpr float SPOON_GRIP = -19.0f;         // where the fist holds the handle, spoon space Y
	constexpr float SPOON_BOWL = 19.0f;          // grip to bowl centre (the pivot)

	const FName NChest(TEXT("spine_05"));
	const FName NUpperL(TEXT("upperarm_l")), NLowerL(TEXT("lowerarm_l")), NHandL(TEXT("hand_l"));
	const FName NUpperR(TEXT("upperarm_r")), NLowerR(TEXT("lowerarm_r")), NHandR(TEXT("hand_r"));

	FTransform RefCS(const FReferenceSkeleton& R, int32 I)
	{
		FTransform T = FTransform::Identity;
		for (; I != INDEX_NONE; I = R.GetParentIndex(I))
		{
			T = T * R.GetRefBonePose()[I];
		}
		return T;
	}

	/** Rotation taking hand-local (F, A) onto component-space (Fd, Ad). */
	FQuat Aim(const FVector& F, const FVector& A, const FVector& Fd, const FVector& Ad)
	{
		const FQuat Local(FRotationMatrix::MakeFromXY(F, A));
		const FQuat Want(FRotationMatrix::MakeFromXY(Fd, Ad));
		return Want * Local.Inverse();
	}

	void Sample(const UAnimSequence* Seq, float T, FPoseContext& Out)
	{
		FAnimationPoseData Data(Out);
		const float Len = FMath::Max(0.01f, Seq->GetPlayLength());
		Seq->GetAnimationPose(Data, FAnimExtractContext(double(FMath::Fmod(FMath::Max(0.0f, T), Len)), false, {}, true));
		Out.Pose[FCompactPoseBoneIndex(0)] = FTransform::Identity;   // the clips carry root motion: keep the root home
	}

	/** A = lerp(A, B, W). */
	void Blend(FPoseContext& A, FPoseContext& B, float W)
	{
		FAnimationPoseData AD(A);
		const FAnimationPoseData BD(B);
		FAnimationRuntime::BlendTwoPosesTogetherInPlace(AD, BD, 1.0f - W);
	}

	FCompactPoseBoneIndex Index(const FBoneContainer& BC, const FName& N)
	{
		const int32 M = BC.GetPoseBoneIndexForBoneName(N);
		return M == INDEX_NONE ? FCompactPoseBoneIndex(INDEX_NONE) : BC.MakeCompactPoseIndex(FMeshPoseBoneIndex(M));
	}
}

float KidPose::StrikeOffset(float T)
{
	constexpr float Down = 0.045f, Hold = 0.05f, Up = 0.25f;
	if (T < 0.0f || T >= Down + Hold + Up)
	{
		return 0.0f;
	}
	if (T < Down)
	{
		const float A = T / Down;
		return A * A;   // accelerating into the pot
	}
	if (T < Down + Hold)
	{
		return 1.0f;
	}
	const float A = (T - Down - Hold) / Up;
	return 1.0f - A * A * (3.0f - 2.0f * A);
}

bool KidPose::HandFrame(const FReferenceSkeleton& R, bool bLeft, FHandFrame& Out)
{
	const FString S = bLeft ? TEXT("_l") : TEXT("_r");
	const int32 H = R.FindBoneIndex(FName(TEXT("hand") + S));
	const int32 Mid = R.FindBoneIndex(FName(TEXT("middle_01") + S));
	const int32 Ix = R.FindBoneIndex(FName(TEXT("index_01") + S));
	const int32 Pk = R.FindBoneIndex(FName(TEXT("pinky_01") + S));
	if (H == INDEX_NONE || Mid == INDEX_NONE || Ix == INDEX_NONE || Pk == INDEX_NONE)
	{
		return false;
	}
	const FTransform HT = RefCS(R, H);
	const FVector Knuckle = HT.InverseTransformPositionNoScale(RefCS(R, Mid).GetLocation());
	Out.F = Knuckle.GetSafeNormal();
	const FVector Across = HT.InverseTransformVectorNoScale(RefCS(R, Ix).GetLocation() - RefCS(R, Pk).GetLocation());
	Out.A = (Across - Out.F * FVector::DotProduct(Across, Out.F)).GetSafeNormal();
	// palm normal: hands are mirror images, so the cross product flips side
	Out.N = FVector::CrossProduct(Out.F, Out.A) * (bLeft ? -1.0f : 1.0f);
	Out.Palm = Out.F * (0.5f * Knuckle.Size()) + Out.N * 2.5f;
	return true;
}

FTransform KidPose::PotGrip(const FHandFrame& H)
{
	// upside down (bottom up, ready to be struck), the lug in the palm, the pot on the palm side
	const FQuat Rot(FRotationMatrix::MakeFromZY(-H.A, -H.N));
	return FTransform(Rot, H.Palm - Rot.RotateVector(POT_LUG * POT_SCALE), FVector(POT_SCALE));
}

FTransform KidPose::SpoonGrip(const FHandFrame& H)
{
	// hammer grip: the handle across the palm, the bowl out of the thumb side, its face toward the knuckles
	const FQuat Rot(FRotationMatrix::MakeFromYZ(H.A, H.F));
	return FTransform(Rot, H.Palm - Rot.RotateVector(FVector(0.0, SPOON_GRIP, 0.0) * SPOON_SCALE), FVector(SPOON_SCALE));
}

void KidPose::AddProps(USkeletalMeshComponent* Sk, TObjectPtr<UStaticMeshComponent>& OutPot, TObjectPtr<UStaticMeshComponent>& OutSpoon)
{
	const USkeletalMesh* M = Sk->GetSkeletalMeshAsset();
	FHandFrame L, R;
	if (!M || !HandFrame(M->GetRefSkeleton(), true, L) || !HandFrame(M->GetRefSkeleton(), false, R))
	{
		return;
	}
	auto Add = [Sk](UStaticMesh* Mesh, FName Bone, const FTransform& Grip) -> UStaticMeshComponent*
	{
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Sk->GetOwner());
		C->SetStaticMesh(Mesh);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetupAttachment(Sk, Bone);
		C->SetRelativeTransform(Grip);
		C->RegisterComponent();
		Sk->GetOwner()->AddInstanceComponent(C);
		return C;
	};
	OutPot = Add(Look::Get<UStaticMesh>(Look::KidPot), NHandL, PotGrip(L));
	OutSpoon = Add(Look::Get<UStaticMesh>(Look::KidSpoon), NHandR, SpoonGrip(R));
	// light aluminium (a kaldero): the pack's dark iron disappears at night
	UMaterialInterface* Alu = Shapes::Lit(Sk->GetOwner(), FLinearColor(0.72f, 0.74f, 0.78f), 0.4f, 0.3f);
	for (UStaticMeshComponent* C : { OutPot.Get(), OutSpoon.Get() })
	{
		for (int32 I = 0; C && I < C->GetNumMaterials(); ++I)
		{
			C->SetMaterial(I, Alu);
		}
	}
}

void FKidAnimProxy::Initialize(UAnimInstance* InAnimInstance)
{
	FAnimInstanceProxy::Initialize(InAnimInstance);
	IdleSeq = Mannequin::Idle();
	WalkSeq = Mannequin::Walk();
	JogSeq = Mannequin::Jog();
	FallSeq = Mannequin::Fall();
	IdleT = FMath::FRandRange(0.0f, 7.0f);   // a row of villagers must not breathe in step
	Phase = FMath::FRand();
	bRefOk = false;
	const USkeletalMeshComponent* C = InAnimInstance->GetSkelMeshComponent();
	const USkeletalMesh* M = C ? C->GetSkeletalMeshAsset() : nullptr;
	if (M)
	{
		const FReferenceSkeleton& R = M->GetRefSkeleton();
		const int32 Ch = R.FindBoneIndex(NChest);
		if (Ch != INDEX_NONE && KidPose::HandFrame(R, true, HandL) && KidPose::HandFrame(R, false, HandR))
		{
			RefChest = RefCS(R, Ch);
			const FTransform PotT = KidPose::PotGrip(HandL);
			PotGripL = FTransform(PotT.GetRotation(), PotT.GetLocation());
			bRefOk = true;
		}
	}
}

void FKidAnimProxy::PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds)
{
	FAnimInstanceProxy::PreUpdate(InAnimInstance, DeltaSeconds);
	const UKidAnim* K = CastChecked<UKidAnim>(InAnimInstance);
	Drive = K->Drive;
	if (K->Strikes != SeenStrikes)
	{
		SeenStrikes = K->Strikes;
		SinceStrike = 0.0f;
		bAccent = K->bAccent;
	}
	if (const USkeletalMeshComponent* C = InAnimInstance->GetSkelMeshComponent())
	{
		MeshScale = FMath::Max(0.1f, float(C->GetComponentScale().Z));
	}
}

void FKidAnimProxy::Update(float Dt)
{
	const float S = Drive.Speed / MeshScale;   // clip units
	IdleT += Dt;
	FallT += Dt;
	SinceStrike += Dt;
	WWalk = FMath::FInterpTo(WWalk, FMath::Clamp(S / 120.0f, 0.0f, 1.0f), Dt, 10.0f);
	WJog = FMath::FInterpTo(WJog, FMath::Clamp((S - WALK_CM_S) / (JOG_CM_S - WALK_CM_S), 0.0f, 1.0f), Dt, 8.0f);
	WAir = FMath::FInterpTo(WAir, Drive.bAir ? 1.0f : 0.0f, Dt, 9.0f);
	WEngaged = FMath::FInterpTo(WEngaged, SinceStrike < ENGAGED_FOR ? 1.0f : 0.0f, Dt, 7.0f);
	// one gait phase for walk and jog (stride-matched: feet don't skate at any speed)
	const float Stride = FMath::Lerp(WALK_CM_S * WALK_CYCLE, JOG_CM_S * JOG_CYCLE, WJog);
	Phase = FMath::Frac(Phase + Dt * FMath::Max(S, 40.0f) / Stride);
}

bool FKidAnimProxy::Evaluate(FPoseContext& Output)
{
	if (!IdleSeq || !WalkSeq || !JogSeq || !FallSeq)
	{
		Output.ResetToRefPose();
		return true;
	}
	Locomotion(Output);
	Arms(Output);
	return true;
}

void FKidAnimProxy::Locomotion(FPoseContext& Output)
{
	Sample(IdleSeq, IdleT, Output);
	if (WWalk > 0.01f)
	{
		FPoseContext Move(Output);
		Sample(WalkSeq, Phase * WALK_CYCLE, Move);
		if (WJog > 0.01f)
		{
			FPoseContext Jog(Output);
			Sample(JogSeq, Phase * JOG_CYCLE, Jog);
			Blend(Move, Jog, WJog);
		}
		Blend(Output, Move, WWalk);
	}
	if (WAir > 0.01f)
	{
		FPoseContext Air(Output);
		Sample(FallSeq, FallT, Air);
		Blend(Output, Air, WAir);
	}
	Output.Pose.NormalizeRotations();
}

void FKidAnimProxy::Arms(FPoseContext& Output)
{
	if (!bRefOk || Drive.Hold != EAnimHold::Pot)
	{
		return;
	}
	const FBoneContainer& BC = Output.Pose.GetBoneContainer();
	const FCompactPoseBoneIndex Ch = Index(BC, NChest);
	const FCompactPoseBoneIndex Ul = Index(BC, NUpperL), Ll = Index(BC, NLowerL), Hl = Index(BC, NHandL);
	const FCompactPoseBoneIndex Ur = Index(BC, NUpperR), Lr = Index(BC, NLowerR), Hr = Index(BC, NHandR);
	if (Ch == INDEX_NONE || Ul == INDEX_NONE || Ll == INDEX_NONE || Hl == INDEX_NONE || Ur == INDEX_NONE || Lr == INDEX_NONE
		|| Hr == INDEX_NONE)
	{
		return;
	}
	FCSPose<FCompactPose> CS;
	CS.InitPose(Output.Pose);
	// torso frame: the chest's turn away from its reference pose; offsets in mesh axes (+X left, +Y forward, +Z up)
	const FTransform Chest = CS.GetComponentSpaceTransform(Ch);
	const FQuat Q = Chest.GetRotation() * RefChest.GetRotation().Inverse();
	const FVector C = Chest.GetLocation();
	auto P = [&](const FVector& V) { return C + Q.RotateVector(V); };
	auto D = [&](const FVector& V) { return Q.RotateVector(V.GetSafeNormal()); };

	auto Solve = [&](FCompactPoseBoneIndex U, FCompactPoseBoneIndex L, FCompactPoseBoneIndex H, const KidPose::FHandFrame& Hand,
		const FVector& Palm, const FQuat& Rot, const FVector& Elbow, float Alpha)
	{
		FTransform UT = CS.GetComponentSpaceTransform(U);
		FTransform LT = CS.GetComponentSpaceTransform(L);
		FTransform HT = CS.GetComponentSpaceTransform(H);
		const FVector Wrist = Palm - Rot.RotateVector(Hand.Palm);
		AnimationCore::SolveTwoBoneIK(UT, LT, HT, UT.GetLocation() + Elbow, Wrist, false, 1.0, 1.0);
		HT.SetRotation(Rot);
		TArray<FBoneTransform, TInlineAllocator<3>> Out;
		Out.Add(FBoneTransform(U, UT));
		Out.Add(FBoneTransform(L, LT));
		Out.Add(FBoneTransform(H, HT));
		CS.LocalBlendCSBoneTransforms(Out, Alpha);
	};

	// left hand: holds the pot by its lug, thumb up, the pot (bottom up) on the palm side toward the middle
	const FVector PalmL = FMath::Lerp(FVector(24, 20, -42), FVector(31, 30, -18), WEngaged);
	const FQuat RotL = Aim(HandL.F, HandL.A, D(FVector(0, 1, -0.25)), D(FVector(0, 0.2, 1)));
	Solve(Ul, Ll, Hl, HandL, P(PalmL), RotL, D(FVector(1, -0.3, -1)) * 30.0f, 1.0f);

	// right hand: spoon raised while banging, whipped down onto the pot's bottom on a strike
	if (WEngaged > 0.01f)
	{
		const FTransform PotCS = PotGripL * CS.GetComponentSpaceTransform(Hl);
		const FVector Bottom = PotCS.GetLocation();   // the pot's pivot is the centre of its bottom
		const float Reach = SPOON_BOWL * SPOON_SCALE;
		const FVector SpoonHit = D(FVector(1, 0.35, -0.25));
		const FVector PalmHit = Bottom - SpoonHit * Reach;
		const FQuat RotHit = Aim(HandR.F, HandR.A, D(FVector(0, 0.2, -1)), SpoonHit);
		const FVector PalmUp = P(FVector(-24, 12, bAccent ? 44 : 36));   // above the head: reads from behind
		const FQuat RotUp = Aim(HandR.F, HandR.A, D(FVector(0.6, 0.5, 0.25)), D(FVector(0.3, -0.2, 1)));
		const float K = KidPose::StrikeOffset(SinceStrike);
		Solve(Ur, Lr, Hr, HandR, FMath::Lerp(PalmUp, PalmHit, K), FQuat::Slerp(RotUp, RotHit, K),
			D(FVector(-1, -0.2, -0.6)) * 30.0f, WEngaged);
	}
	FCSPose<FCompactPose>::ConvertComponentPosesToLocalPoses(MoveTemp(CS), Output.Pose);
}
