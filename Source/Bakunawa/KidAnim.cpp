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
	const FName NPelvis(TEXT("pelvis")), NNeck(TEXT("neck_01"));
	const FName NThighL(TEXT("thigh_l")), NCalfL(TEXT("calf_l")), NFootL(TEXT("foot_l"));
	const FName NThighR(TEXT("thigh_r")), NCalfR(TEXT("calf_r")), NFootR(TEXT("foot_r"));
	constexpr float DRUM_REACH = 36.0f;   // chest to the drum's side, mesh units (Lolo stands 0.35 m from it)

	float Wave(float T, float Freq) { return FMath::Sin(T * Freq * UE_TWO_PI); }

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

float KidPose::SpoonWeight(float Engaged, float SecondsSinceStrike)
{
	// a strike from the relaxed carry swings the arm in for the stroke instead of waiting for it to ease up
	return FMath::Max(Engaged, StrikeOffset(SecondsSinceStrike));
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
		if (bAccent || (SeenStrikes & 1))
		{
			SinceR = 0.0f;
		}
		if (bAccent || !(SeenStrikes & 1))
		{
			SinceL = 0.0f;
		}
	}
	if (const USkeletalMeshComponent* C = InAnimInstance->GetSkelMeshComponent())
	{
		MeshScale = FMath::Max(0.1f, float(C->GetComponentScale().Z));
	}
}

void FKidAnimProxy::Update(float Dt)
{
	const float S = Drive.bSwim ? 0.0f : Drive.Speed / MeshScale;   // clip units; swimmers kick instead of walking
	IdleT += Dt;
	FallT += Dt;
	SinceStrike += Dt;
	SinceL += Dt;
	SinceR += Dt;
	SwimPhase = FMath::Frac(SwimPhase + Dt / 1.1f);
	WSwim = FMath::FInterpTo(WSwim, Drive.bSwim ? 1.0f : 0.0f, Dt, 6.0f);
	WKnock = FMath::FInterpTo(WKnock, Drive.bKnock ? 1.0f : 0.0f, Dt, 10.0f);
	WCheer = FMath::FInterpTo(WCheer, Drive.bCheer ? 1.0f : 0.0f, Dt, 4.0f);
	WCower = FMath::FInterpTo(WCower, Drive.bCower ? 1.0f : 0.0f, Dt, 6.0f);
	WHurt = FMath::FInterpTo(WHurt, Drive.bHurt ? 1.0f : 0.0f, Dt, 5.0f);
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
	if (bRefOk)
	{
		FCSPose<FCompactPose> CS;
		CS.InitPose(Output.Pose);
		Body(CS);
		Arms(CS);
		FCSPose<FCompactPose>::ConvertComponentPosesToLocalPoses(MoveTemp(CS), Output.Pose);
	}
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

void FKidAnimProxy::Body(FCSPose<FCompactPose>& CS)
{
	const FBoneContainer& BC = CS.GetPose().GetBoneContainer();
	const FCompactPoseBoneIndex Pel = Index(BC, NPelvis);
	const FCompactPoseBoneIndex Leg[2][3] = { { Index(BC, NThighL), Index(BC, NCalfL), Index(BC, NFootL) },
		{ Index(BC, NThighR), Index(BC, NCalfR), Index(BC, NFootR) } };
	if (Pel == INDEX_NONE || Leg[0][2] == INDEX_NONE || Leg[1][2] == INDEX_NONE)
	{
		return;
	}
	const float Still = 1.0f - WWalk;
	const float Bounce = SinceStrike < 0.35f ? FMath::Sin(UE_PI * SinceStrike / 0.35f) : 0.0f;
	// degrees, + = lean back: swimmers lie forward, the knocked reel back, the frozen hunch
	// the hurt sit low and hunch over, rocking a little
	const float Pitch = -35.0f * WSwim + (16.0f + 6.0f * Wave(IdleT, 2.7f)) * WKnock - 24.0f * WCower * Still
		- (26.0f + 3.0f * Wave(IdleT, 1.9f)) * WHurt;
	const float Drop = 22.0f * WCower * Still + 7.0f * Bounce * WCheer + 46.0f * WHurt;   // crouch / bounce / down hurt, cm
	if (FMath::Abs(Pitch) < 0.2f && Drop < 0.2f && WSwim < 0.01f)
	{
		return;
	}
	const FTransform Feet[2] = { CS.GetComponentSpaceTransform(Leg[0][2]), CS.GetComponentSpaceTransform(Leg[1][2]) };
	FTransform P = CS.GetComponentSpaceTransform(Pel);
	P.SetRotation(FQuat(FVector(1, 0, 0), FMath::DegreesToRadians(Pitch)) * P.GetRotation());
	P.AddToTranslation(FVector(0, 0, -Drop));
	CS.SafeSetCSBoneTransforms({ FBoneTransform(Pel, P) });
	// a swimmer keeps the face out of the water, looking ahead
	const FCompactPoseBoneIndex Neck = Index(BC, NNeck);
	if (WSwim > 0.01f && Neck != INDEX_NONE)
	{
		FTransform N = CS.GetComponentSpaceTransform(Neck);
		N.SetRotation(FQuat(FVector(1, 0, 0), FMath::DegreesToRadians(30.0f * WSwim)) * N.GetRotation());
		CS.SafeSetCSBoneTransforms({ FBoneTransform(Neck, N) });
	}
	for (int32 Side = 0; Side < 2; ++Side)
	{
		if (Leg[Side][0] == INDEX_NONE || Leg[Side][1] == INDEX_NONE)
		{
			continue;
		}
		if (WSwim > 0.01f)
		{
			// flutter kick, the legs opposite
			FTransform T = CS.GetComponentSpaceTransform(Leg[Side][0]);
			const float Kick = 20.0f * WSwim * Wave(SwimPhase * 2.0f + (Side ? 0.5f : 0.0f), 1.0f);
			T.SetRotation(FQuat(FVector(1, 0, 0), FMath::DegreesToRadians(Kick)) * T.GetRotation());
			CS.SafeSetCSBoneTransforms({ FBoneTransform(Leg[Side][0], T) });
		}
		else
		{
			// feet stay where the clip put them (the body crouched / bounced / hunched over them)
			FTransform Th = CS.GetComponentSpaceTransform(Leg[Side][0]);
			FTransform Ca = CS.GetComponentSpaceTransform(Leg[Side][1]);
			FTransform Ft = CS.GetComponentSpaceTransform(Leg[Side][2]);
			AnimationCore::SolveTwoBoneIK(Th, Ca, Ft, Ca.GetLocation() + FVector(0, 40, 0), Feet[Side].GetLocation(), false, 1.0, 1.0);
			Ft.SetRotation(Feet[Side].GetRotation());
			TArray<FBoneTransform, TInlineAllocator<3>> Out;
			Out.Add(FBoneTransform(Leg[Side][0], Th));
			Out.Add(FBoneTransform(Leg[Side][1], Ca));
			Out.Add(FBoneTransform(Leg[Side][2], Ft));
			CS.LocalBlendCSBoneTransforms(Out, 1.0f);
		}
	}
}

void FKidAnimProxy::Arms(FCSPose<FCompactPose>& CS)
{
	if (Drive.Hold == EAnimHold::None && WSwim + WKnock + WCheer + WCower + WHurt < 0.01f)
	{
		return;
	}
	const FBoneContainer& BC = CS.GetPose().GetBoneContainer();
	const FCompactPoseBoneIndex Ch = Index(BC, NChest);
	const FCompactPoseBoneIndex Arm[2][3] = { { Index(BC, NUpperL), Index(BC, NLowerL), Index(BC, NHandL) },
		{ Index(BC, NUpperR), Index(BC, NLowerR), Index(BC, NHandR) } };
	if (Ch == INDEX_NONE)
	{
		return;
	}
	for (const auto& A : Arm)
	{
		if (A[0] == INDEX_NONE || A[1] == INDEX_NONE || A[2] == INDEX_NONE)
		{
			return;
		}
	}
	// torso frame: the chest's turn away from its reference pose; offsets in mesh axes (+X left, +Y forward, +Z up)
	const FTransform Chest = CS.GetComponentSpaceTransform(Ch);
	const FQuat Q = Chest.GetRotation() * RefChest.GetRotation().Inverse();
	const FVector C = Chest.GetLocation();
	auto P = [&](const FVector& V) { return C + Q.RotateVector(V); };
	auto D = [&](const FVector& V) { return Q.RotateVector(V.GetSafeNormal()); };

	// Side 0 = left (s = +1, mesh +X), 1 = right (s = -1)
	auto Solve = [&](int32 Side, const FVector& Palm, const FVector& Fd, const FVector& Ad, const FVector& Elbow, float Alpha)
	{
		if (Alpha < 0.01f)
		{
			return;
		}
		const KidPose::FHandFrame& Hand = Side == 0 ? HandL : HandR;
		const FQuat Rot = Aim(Hand.F, Hand.A, Fd, Ad);
		FTransform UT = CS.GetComponentSpaceTransform(Arm[Side][0]);
		FTransform LT = CS.GetComponentSpaceTransform(Arm[Side][1]);
		FTransform HT = CS.GetComponentSpaceTransform(Arm[Side][2]);
		const FVector Wrist = Palm - Rot.RotateVector(Hand.Palm);
		AnimationCore::SolveTwoBoneIK(UT, LT, HT, UT.GetLocation() + Elbow * 30.0f, Wrist, false, 1.0, 1.0);
		HT.SetRotation(Rot);
		TArray<FBoneTransform, TInlineAllocator<3>> Out;
		Out.Add(FBoneTransform(Arm[Side][0], UT));
		Out.Add(FBoneTransform(Arm[Side][1], LT));
		Out.Add(FBoneTransform(Arm[Side][2], HT));
		CS.LocalBlendCSBoneTransforms(Out, Alpha);
	};

	if (Drive.Hold == EAnimHold::Pot)
	{
		// left hand: holds the pot by its lug, thumb up, the pot (bottom up) on the palm side toward the middle
		const FVector PalmL = FMath::Lerp(FVector(24, 20, -42), FVector(31, 30, -18), WEngaged);
		Solve(0, P(PalmL), D(FVector(0, 1, -0.25)), D(FVector(0, 0.2, 1)), D(FVector(1, -0.3, -1)), 1.0f);
		// right hand: spoon raised while banging, whipped down onto the pot's bottom on a strike
		const float WSpoon = KidPose::SpoonWeight(WEngaged, SinceStrike);
		if (WSpoon > 0.01f)
		{
			const FTransform PotCS = PotGripL * CS.GetComponentSpaceTransform(Arm[0][2]);
			const FVector Bottom = PotCS.GetLocation();   // the pot's pivot is the centre of its bottom
			const FVector SpoonHit = D(FVector(1, 0.35, -0.25));
			const FVector PalmHit = Bottom - SpoonHit * (SPOON_BOWL * SPOON_SCALE);
			const FVector PalmUp = P(FVector(-24, 12, bAccent ? 44 : 36));   // above the head: reads from behind
			const float K = KidPose::StrikeOffset(SinceStrike);
			const FVector Fd = FMath::Lerp(D(FVector(0.6, 0.5, 0.25)), D(FVector(0, 0.2, -1)), K);
			const FVector Ad = FMath::Lerp(D(FVector(0.3, -0.2, 1)), SpoonHit, K);
			Solve(1, FMath::Lerp(PalmUp, PalmHit, K), Fd, Ad, D(FVector(-1, -0.2, -0.6)), WSpoon);
		}
	}
	else if (Drive.Hold == EAnimHold::Drum)
	{
		// Lolo: palms on the drum's side, pulled back between beats; one hand a beat, both on the accent
		for (int32 Side = 0; Side < 2; ++Side)
		{
			const float S = Side == 0 ? 1.0f : -1.0f;
			const float K = KidPose::StrikeOffset(Side == 0 ? SinceL : SinceR);
			const FVector Palm = FMath::Lerp(FVector(S * 19, 14, -4), FVector(S * 14, DRUM_REACH, -24), K);
			Solve(Side, P(Palm), D(FVector(0, 0.3, 1)), D(FVector(-S, 0, 0)), D(FVector(S, -0.2, -1)), 1.0f);
		}
	}

	for (int32 Side = 0; Side < 2; ++Side)
	{
		const float S = Side == 0 ? 1.0f : -1.0f;
		// swimming: breaststroke-ish loops at the waterline, palms down
		const float A = UE_TWO_PI * SwimPhase;
		const FVector Swim(S * (8 + 15 * (1 - FMath::Cos(A))), 30 + 12 * FMath::Cos(A) - 8 * FMath::Sin(A), -16 + 3 * FMath::Sin(A));
		Solve(Side, P(Swim), D(FVector(S * 0.3f, 1, -0.3f)), D(FVector(-S, 0, 0)), D(FVector(S, -0.2f, -0.5f)), WSwim);
		// panic (thrown by the tail, or running home scared): arms up and flailing
		const float W = IdleT * 2.3f + Side * 0.37f;
		const FVector Up(S * (30 + 5 * Wave(W, 1.0f)), 6 + 5 * Wave(W, 1.3f), 40 + 7 * Wave(W, 0.8f));
		Solve(Side, P(Up), D(FVector(S * 0.5f, 0.1f, 1)), D(FVector(0, -1, 0)), D(FVector(S, -0.3f, 0)), FMath::Max(WKnock, WCower * WWalk));
		// cheer: arms up in a V, pumping on the beat
		const float Pump = SinceStrike < 0.35f ? FMath::Sin(UE_PI * SinceStrike / 0.35f) : 0.0f;
		const FVector Cheer(S * 24, 8, 44 + 8 * Pump);
		Solve(Side, P(Cheer), D(FVector(S * 0.4f, 0.1f, 1)), D(FVector(0, -1, 0)), D(FVector(S, -0.2f, -0.3f)), WCheer);
	}
	// frozen in the dark: the pot held up in front of the face like a shield, the other hand over the head
	const float Cower = WCower * (1.0f - WWalk);
	Solve(0, P(FVector(22, 30, 16)), D(FVector(0, 1, -0.25)), D(FVector(0, 0.2, 1)), D(FVector(1, -0.3, -1)), Cower);
	Solve(1, P(FVector(-8, 6, 30)), D(FVector(0.7, 0.7, 0)), D(FVector(0.7, -0.7, 0)), D(FVector(-1, 0.3, -0.3)), Cower);
	// hurt: the pot rests low on the knee, the other hand clutches the hurt arm
	Solve(0, P(FVector(16, 26, -18)), D(FVector(0, 1, -0.6)), D(FVector(0, 0.3, 1)), D(FVector(1, -0.3, -1)), WHurt);
	Solve(1, P(FVector(12, 16, 18)), D(FVector(1, 0.4, 0)), D(FVector(0.3, -1, 0)), D(FVector(-1, 0.3, -0.6)), WHurt);
}
