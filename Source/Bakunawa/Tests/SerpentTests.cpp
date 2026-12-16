// The Bakunawa's body (docs/superpowers/specs/2026-12-16-bakunawa-model-design.md): one inextensible chain posed
// from the head down, physics and anatomy rules as checks. Godot space.
#include "Misc/AutomationTest.h"
#include "SerpentPose.h"
#include "Tune.h"

#if WITH_AUTOMATION_TESTS

static constexpr EAutomationTestFlags SerpentTestFlags =
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter;

namespace
{
	// the head as the game moves it (Serpent.cpp): rise 0..1, a slow bob, facing the moon (a roar: lunging at the
	// village; a turn: the head swung YawDeg away from the moon, the joint drifting toward the shore as it turns)
	SerpentPose::FIn HeadAt(float Rise, float T, bool bRoar = false, float YawDeg = 0.0f)
	{
		SerpentPose::FIn In;
		In.T = T;
		// Serpent.cpp's lunge at full (a roar): 6 m up, 12 m in
		In.Joint = FVector(0.0, FMath::Lerp(-18.0f, 7.0f, Rise) + FMath::Sin(T * 1.3f) * 0.8f + (bRoar ? 6.0f : 0.0f), bRoar ? -30.0 : -42.0);
		const FVector Look = bRoar ? FVector(0, 6, 10) : Tune::MOON_POS;
		In.Fwd = (Look - In.Joint).GetSafeNormal();
		if (YawDeg != 0.0f)
		{
			In.Joint.Z = -42.0 + 12.0 * FMath::Abs(YawDeg) / 180.0;
			const float A = FMath::DegreesToRadians(YawDeg);
			In.Fwd = FVector(FMath::Sin(A), 0.05f, -FMath::Cos(A)).GetSafeNormal();
		}
		return In;
	}

	TArray<SerpentPose::FIn> Sweep()
	{
		TArray<SerpentPose::FIn> All;
		for (float Rise : { 0.5f, 1.0f })
		{
			for (float T = 0.0f; T < 12.0f; T += 0.41f)
			{
				All.Add(HeadAt(Rise, T));
			}
		}
		for (float T = 0.0f; T < 6.0f; T += 0.53f)
		{
			All.Add(HeadAt(1.0f, T, true));
		}
		for (float Yaw : { 45.0f, 90.0f, 135.0f, 170.0f, -45.0f, -90.0f, -135.0f, -170.0f })
		{
			All.Add(HeadAt(1.0f, 1.0f, false, Yaw));
		}
		// aiming the tongue (lunge 0.6, smoothed: 0.65): looking at kids across the village, and on the way round
		const float L = 0.648f;
		for (const FVector& Kid : { FVector(0, 1, 0), FVector(-40, 1, 4), FVector(40, 1, 4), FVector(-30, 1, 34), FVector(28, 1, 34) })
		{
			for (float Turn : { 0.5f, 1.0f })
			{
				SerpentPose::FIn In = HeadAt(1.0f, 2.0f);
				In.Joint += FVector(0.0, L * 6.0f, L * 12.0f);
				const FVector Moon = (Tune::MOON_POS - In.Joint).GetSafeNormal();
				FVector F = Moon;
				for (int32 K = 0; K < 200 && !F.Equals((Kid - In.Joint).GetSafeNormal(), 1e-4); ++K)
				{
					F = SerpentPose::TurnToward(F, (Kid - In.Joint).GetSafeNormal(), 2.2f, 1.0f / 30.0f);
					if (Turn < 1.0f && FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(F | Moon, -1.0, 1.0))) > 90.0)
					{
						break;   // half way round: looking along the shore
					}
				}
				In.Fwd = F;
				All.Add(In);
			}
		}
		SerpentPose::FIn Rippled = HeadAt(1.0f, 3.0f);
		for (float A = 0.0f; A < 3.0f; A += 0.25f)
		{
			Rippled.RippleAge = A;
			All.Add(Rippled);
		}
		return All;
	}

	float AngleDeg(const FVector& A, const FVector& B)
	{
		return FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(float(A.GetSafeNormal() | B.GetSafeNormal()), -1.0f, 1.0f)));
	}

	// the roll between two neighbouring bones: carry the first's up along the smallest rotation that takes its
	// tangent to the second's, then the angle left over (bending is not twisting)
	float RollDeg(const FVector& T0, const FVector& U0, const FVector& T1, const FVector& U1)
	{
		const FQuat Q = FQuat::FindBetweenNormals(T0.GetSafeNormal(), T1.GetSafeNormal());
		return AngleDeg(Q.RotateVector(U0), U1);
	}

	// how deep the body goes into a kubo it is not aimed at (m; <= 0: clear). A kubo is 7.2 m wide, deep and tall;
	// one whose footprint is in the slam's red circle may be hit.
	float HouseClip(const SerpentPose::FOut& Out, const FVector& Target)
	{
		float Worst = -99.0f;
		for (const FVector2D& H : Tune::HOUSE_SPOTS)
		{
			const float Dx = FMath::Max(FMath::Abs(float(Target.X - H.X)) - 3.6f, 0.0f);
			const float Dz = FMath::Max(FMath::Abs(float(Target.Z - H.Y)) - 3.6f, 0.0f);
			if (FMath::Sqrt(Dx * Dx + Dz * Dz) < Tune::SLAM_R)
			{
				continue;
			}
			for (int32 I = 0; I < Out.Fine.Num(); ++I)
			{
				const FVector& P = Out.Fine[I];
				if (FMath::Abs(float(P.X - H.X)) < 3.6f && FMath::Abs(float(P.Z - H.Y)) < 3.6f)
				{
					Worst = FMath::Max(Worst, 7.2f - (float(P.Y) - SerpentPose::Radius(I * SerpentPose::FINE_STEP)));
				}
			}
		}
		return Worst;
	}

	// the places a slam aims at by design: every door (the drummers stand there), every house and the bell
	TArray<FVector> VillageTargets()
	{
		TArray<FVector> Ts;
		for (const FVector2D& S : Tune::HOUSE_SPOTS)
		{
			Ts.Add(FVector(S.X, 0, S.Y - 3.0));
			Ts.Add(FVector(S.X, 0, S.Y));
		}
		Ts.Add(Tune::BELL_POS);
		return Ts;
	}

	// everywhere you can stand (BakunawaGame_World.cpp's invisible walls: x +-42.5, z up to 36.5)
	TArray<FVector> WalkableGrid()
	{
		TArray<FVector> Ts;
		for (float X = -42.0f; X <= 42.0f; X += 6.0f)
		{
			for (float Z = 0.0f; Z <= 36.0f; Z += 4.0f)
			{
				Ts.Add(FVector(X, 0, Z));
			}
		}
		return Ts;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaSerpentInextensibleTest, "Bakunawa.Serpent.Inextensible", SerpentTestFlags)
bool FBakunawaSerpentInextensibleTest::RunTest(const FString&)
{
	const TArray<float> S = SerpentPose::DefaultBoneS();
	TestEqual(TEXT("40 spine bones + the tail tip"), S.Num(), SerpentPose::SPINE_N + 1);
	TestTrue(TEXT("the tip is at the body's length"), FMath::IsNearlyEqual(S.Last(), SerpentPose::BodyLen(), 0.01f));
	float Worst = 0.0f;
	for (const SerpentPose::FIn& In : Sweep())
	{
		SerpentPose::FOut Out;
		SerpentPose::Pose(S, In, Out);
		if (!TestEqual(TEXT("a point per bone"), Out.P.Num(), S.Num()))
		{
			return false;
		}
		Worst = FMath::Max(Worst, SerpentPose::MaxSpacingError(Out));
	}
	TestTrue(FString::Printf(TEXT("bones keep their rest spacing (worst %.3f)"), Worst), Worst < 0.03f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaSerpentBendTest, "Bakunawa.Serpent.BendLimit", SerpentTestFlags)
bool FBakunawaSerpentBendTest::RunTest(const FString&)
{
	const TArray<float> S = SerpentPose::DefaultBoneS();
	float Worst = 99.0f;
	for (const SerpentPose::FIn& In : Sweep())
	{
		SerpentPose::FOut Out;
		SerpentPose::Pose(S, In, Out);
		Worst = FMath::Min(Worst, SerpentPose::MinBendRatio(Out));
	}
	// the old graybox humps (4.2 m over a 29 m wave) bent at 5.1 m around a 4.4 m body: ratio ~1.2
	TestTrue(FString::Printf(TEXT("no bend tighter than %.2f x the body radius (worst %.2f)"), SerpentPose::BEND_MIN, Worst),
		Worst >= SerpentPose::BEND_MIN * 0.97f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaSerpentFramesTest, "Bakunawa.Serpent.Frames", SerpentTestFlags)
bool FBakunawaSerpentFramesTest::RunTest(const FString&)
{
	const TArray<float> S = SerpentPose::DefaultBoneS();
	float WorstTwist = 0.0f, WorstBelly = 1.0f, WorstOrtho = 0.0f;
	for (const SerpentPose::FIn& In : Sweep())
	{
		SerpentPose::FOut Out;
		SerpentPose::Pose(S, In, Out);
		for (int32 I = 0; I < S.Num(); ++I)
		{
			WorstOrtho = FMath::Max(WorstOrtho, FMath::Abs(float(Out.Tan[I] | Out.Up[I])));
			WorstOrtho = FMath::Max(WorstOrtho, FMath::Abs(float(Out.Tan[I].Size()) - 1.0f));
			WorstOrtho = FMath::Max(WorstOrtho, FMath::Abs(float(Out.Up[I].Size()) - 1.0f));
			if (I > 0)
			{
				WorstTwist = FMath::Max(WorstTwist, RollDeg(Out.Tan[I - 1], Out.Up[I - 1], Out.Tan[I], Out.Up[I]));
			}
			if (S[I] > 35.0f)
			{
				WorstBelly = FMath::Min(WorstBelly, float(Out.Up[I].Y));   // swimming: the belly faces down
			}
		}
	}
	TestTrue(FString::Printf(TEXT("frames are orthonormal (worst %.4f)"), WorstOrtho), WorstOrtho < 0.01f);
	TestTrue(FString::Printf(TEXT("no twist between neighbouring bones (worst %.1f deg)"), WorstTwist), WorstTwist < 20.0f);
	TestTrue(FString::Printf(TEXT("the swimming body keeps its back up (worst up.y %.2f)"), WorstBelly), WorstBelly > 0.6f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaSerpentNeckTest, "Bakunawa.Serpent.NeckJoin", SerpentTestFlags)
bool FBakunawaSerpentNeckTest::RunTest(const FString&)
{
	const TArray<float> S = SerpentPose::DefaultBoneS();
	for (const SerpentPose::FIn& In : Sweep())
	{
		SerpentPose::FOut Out;
		SerpentPose::Pose(S, In, Out);
		TestTrue(TEXT("the first bone sits at the skull base"), Out.P[0].Equals(In.Joint, 0.05));
		const float A = AngleDeg(Out.Tan[0], -In.Fwd);
		if (!TestTrue(FString::Printf(TEXT("the neck leaves the skull in line with it (%.1f deg)"), A), A < 12.0f))
		{
			return false;
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaSerpentSeaTest, "Bakunawa.Serpent.StaysInSea", SerpentTestFlags)
bool FBakunawaSerpentSeaTest::RunTest(const FString&)
{
	const TArray<float> S = SerpentPose::DefaultBoneS();
	float Nearest = -99.0f;
	for (const SerpentPose::FIn& In : Sweep())
	{
		SerpentPose::FOut Out;
		SerpentPose::Pose(S, In, Out);
		for (const FVector& P : Out.P)
		{
			Nearest = FMath::Max(Nearest, float(P.Z));
		}
	}
	TestTrue(FString::Printf(TEXT("the swimming body stays off the beach (nearest z %.1f)"), Nearest), Nearest < -8.0f);

	// gone: rise 0 and presence 0 hide every part of the body under the sea
	SerpentPose::FIn In = HeadAt(0.0f, 2.0f);
	In.Presence = 0.0f;
	SerpentPose::FOut Out;
	SerpentPose::Pose(S, In, Out);
	float Top = -99.0f;
	for (int32 I = 0; I < S.Num(); ++I)
	{
		Top = FMath::Max(Top, float(Out.P[I].Y) + SerpentPose::Radius(S[I]));
	}
	TestTrue(FString::Printf(TEXT("hidden under the sea (highest skin %.1f)"), Top), Top < Tune::SEA_Y);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaSerpentReachTest, "Bakunawa.Serpent.SlamReachesVillage", SerpentTestFlags)
bool FBakunawaSerpentReachTest::RunTest(const FString&)
{
	// slams come only when the serpent has fully risen; its head bobs 0.8 m up and down
	for (float T : { 1.21f, 3.62f })
	{
		const SerpentPose::FIn In = HeadAt(1.0f, T);
		for (const FVector& Tg : VillageTargets())
		{
			if (!TestTrue(FString::Printf(TEXT("the tail reaches (%.0f, %.0f), head bob t %.2f"), Tg.X, Tg.Z, T), SerpentPose::PlanSlam(In, Tg).bValid))
			{
				return false;
			}
			TestTrue(TEXT("a reachable target stays put"), SerpentPose::Reachable(In, Tg).Equals(Tg, 0.01));
		}
		// nowhere to hide from it: a spot past its reach still ends up inside the red circle
		float Worst = 0.0f;
		FVector WorstAt = FVector::ZeroVector;
		for (const FVector& Tg : WalkableGrid())
		{
			const float D = FVector::Dist(SerpentPose::Reachable(In, Tg), Tg);
			if (D > Worst)
			{
				Worst = D;
				WorstAt = Tg;
			}
		}
		TestTrue(FString::Printf(TEXT("every walkable spot is under the circle (worst %.1f m off at (%.0f, %.0f))"), Worst, WorstAt.X, WorstAt.Z),
			Worst < Tune::SLAM_R - 1.5f);
	}
	const SerpentPose::FIn In = HeadAt(1.0f, 1.0f);
	const FVector Far(0, 0, 80);
	const FVector R = SerpentPose::Reachable(In, Far);
	TestTrue(TEXT("too far inland: pulled toward the sea"), R.Z < Far.Z && R.Z > 30.0);
	TestTrue(TEXT("...to a place it reaches"), SerpentPose::PlanSlam(In, R).bValid);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaSerpentSlamTest, "Bakunawa.Serpent.SlamStrike", SerpentTestFlags)
bool FBakunawaSerpentSlamTest::RunTest(const FString&)
{
	const TArray<float> S = SerpentPose::DefaultBoneS();
	TestTrue(TEXT("the hit lands when the hazard's red circle resolves"), FMath::IsNearlyEqual(SerpentPose::SLAM_HIT, float(Tune::SLAM_TELE)));
	TArray<FVector> Targets = { FVector(-31, 0, 8), FVector(-5, 0, 27), FVector(32, 0, 21), FVector(0, 0, 4), Tune::BELL_POS };
	for (const FVector& Target : Targets)
	{
		SerpentPose::FIn In = HeadAt(1.0f, 0.0f);
		In.bSlam = true;
		In.Slam = SerpentPose::PlanSlam(In, Target);
		if (!TestTrue(FString::Printf(TEXT("a slam at (%.0f, %.0f) is planned"), Target.X, Target.Z), In.Slam.bValid))
		{
			return false;
		}
		SerpentPose::FOut Out, Last;
		float WorstSpacing = 0.0f, WorstBend = 99.0f, FastestTip = 0.0f, FastestBone = 0.0f, WorstClip = -99.0f;
		bool bAllReach = true;
		const float Dt = 1.0f / 30.0f;
		for (int32 K = 0; K * Dt <= SerpentPose::SLAM_END + 0.2f; ++K)
		{
			const float A = K * Dt;
			In.SlamAge = A;
			In.T = A;
			In.bSlam = A < SerpentPose::SLAM_END;   // the game drops the slam when it ends: the body must already be home
			SerpentPose::Pose(S, In, Out);
			bAllReach &= Out.bReach;
			WorstSpacing = FMath::Max(WorstSpacing, SerpentPose::MaxSpacingError(Out));
			WorstBend = FMath::Min(WorstBend, SerpentPose::MinBendRatio(Out));
			WorstClip = FMath::Max(WorstClip, HouseClip(Out, Target));
			if (K > 0)
			{
				FastestTip = FMath::Max(FastestTip, float(FVector::Dist(Out.P.Last(), Last.P.Last()) / Dt));
				for (int32 I = 0; I < S.Num(); ++I)
				{
					FastestBone = FMath::Max(FastestBone, float(FVector::Dist(Out.P[I], Last.P[I]) / Dt));
				}
			}
			Last = Out;
			if (FMath::Abs(A - 0.2f) < Dt * 0.5f)
			{
				TestTrue(TEXT("dipping: the tail is still under water"), Out.P.Last().Y < Tune::SEA_Y);
			}
			if (FMath::Abs(A - 1.3f) < Dt * 0.5f)
			{
				TestTrue(FString::Printf(TEXT("wound up: the tail stands high over the shore (tip y %.1f)"), Out.P.Last().Y), Out.P.Last().Y > 10.0);
			}
			if (FMath::Abs(A - SerpentPose::SLAM_HIT) < Dt * 0.5f)
			{
				const float Miss = FVector::Dist(Out.P.Last(), SerpentPose::HitPoint(Target));
				TestTrue(FString::Printf(TEXT("the tip lands on (%.0f, %.0f): %.2f m off"), Target.X, Target.Z, Miss), Miss < 0.8f);
				TestTrue(TEXT("...on the ground, not under it"), Out.P.Last().Y > -0.1 && Out.P.Last().Y < 2.5);
			}
		}
		TestTrue(TEXT("the route is long enough all the way"), bAllReach);
		TestTrue(FString::Printf(TEXT("slam: bones keep their spacing (worst %.3f)"), WorstSpacing), WorstSpacing < 0.03f);
		TestTrue(FString::Printf(TEXT("slam: no bend tighter than the body (worst %.2f)"), WorstBend), WorstBend >= 1.1f);
		TestTrue(FString::Printf(TEXT("slam: the tip never teleports (fastest %.0f m/s)"), FastestTip), FastestTip < 220.0f);
		TestTrue(FString::Printf(TEXT("slam: no bone jumps, slides home included (fastest %.0f m/s)"), FastestBone), FastestBone < 250.0f);
		TestTrue(FString::Printf(TEXT("slam: the tail goes over the other houses (deepest %.1f m in)"), WorstClip), WorstClip <= 0.0f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaSerpentRippleTest, "Bakunawa.Serpent.FlinchRipple", SerpentTestFlags)
bool FBakunawaSerpentRippleTest::RunTest(const FString&)
{
	const TArray<float> S = SerpentPose::DefaultBoneS();
	SerpentPose::FIn In = HeadAt(1.0f, 2.0f);
	SerpentPose::FOut Calm, Hit;
	SerpentPose::Pose(S, In, Calm);
	In.RippleAge = 0.8f;
	SerpentPose::Pose(S, In, Hit);
	float Most = 0.0f, MostS = 0.0f;
	for (int32 I = 0; I < S.Num(); ++I)
	{
		const float D = FMath::Abs(float(Hit.P[I].Y - Calm.P[I].Y));
		if (D > Most)
		{
			Most = D;
			MostS = S[I];
		}
	}
	TestTrue(FString::Printf(TEXT("a flinch sends a ripple down the body (%.1f m)"), Most), Most > 1.0f);
	TestTrue(FString::Printf(TEXT("...travelling away from the head (at %.0f m after 0.8 s)"), MostS), MostS > 25.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaSerpentTurnTest, "Bakunawa.Serpent.TurnRate", SerpentTestFlags)
bool FBakunawaSerpentTurnTest::RunTest(const FString&)
{
	const FVector A(0, 0, -1), B(0, 0, 1), C(1, 0, 0);
	const FVector R1 = SerpentPose::TurnToward(A, C, 1.5f, 0.1f);
	TestTrue(TEXT("a 20 m head turns at most its rate per frame"), FMath::IsNearlyEqual(AngleDeg(A, R1), FMath::RadiansToDegrees(0.15f), 0.1f));
	TestTrue(TEXT("...toward the target"), AngleDeg(R1, C) < 90.0f);
	const FVector R2 = SerpentPose::TurnToward(A, B, 1.5f, 0.1f);
	TestTrue(TEXT("opposite vectors: still a unit vector, no NaN"), FMath::IsNearlyEqual(float(R2.Size()), 1.0f, 1e-3f) && !R2.ContainsNaN());
	TestTrue(TEXT("...and it moved"), AngleDeg(A, R2) > 5.0f);
	TestTrue(TEXT("close enough: lands exactly"), SerpentPose::TurnToward(C, (C + FVector(0, 0.01, 0)).GetSafeNormal(), 1.5f, 0.1f).Equals((C + FVector(0, 0.01, 0)).GetSafeNormal(), 1e-4));

	// from the moon (behind it, over the sea) round to a kid in the village: the head swings round, never over its back
	for (const FVector& Joint : { FVector(0.0, 7.6, -42.0), FVector(0.0, 11.0, -36.0) })   // as the lunge starts, and at full lunge
	for (const FVector& Kid : { FVector(0, 1, 0), FVector(0.3, 1, 10), FVector(-40, 1, 4), FVector(28, 1, 34) })
	{
		const FVector Moon = (Tune::MOON_POS - Joint).GetSafeNormal();
		const FVector Want = (Kid - Joint).GetSafeNormal();
		FVector Cur = Moon;
		double Highest = -1.0, Lowest = 1.0;
		int32 Frames = 0;
		for (; Frames < 300 && !Cur.Equals(Want, 1e-4); ++Frames)
		{
			const FVector Next = SerpentPose::TurnToward(Cur, Want, 2.2f, 1.0f / 30.0f);
			TestTrue(TEXT("...never faster than its rate"), AngleDeg(Cur, Next) <= FMath::RadiansToDegrees(2.2f / 30.0f) + 0.01f);
			Cur = Next;
			Highest = FMath::Max(Highest, Cur.Y);
			Lowest = FMath::Min(Lowest, Cur.Y);
		}
		TestTrue(FString::Printf(TEXT("moon to (%.0f, %.0f): ...nor down through the sea (lowest %.2f)"), Kid.X, Kid.Z, Lowest),
			Lowest >= FMath::Min(Moon.Y, Want.Y) - 0.02);
		TestTrue(FString::Printf(TEXT("moon to (%.0f, %.0f): the head turns round, not up over its back (highest %.2f)"), Kid.X, Kid.Z, Highest),
			Highest <= FMath::Max(Moon.Y, Want.Y) + 0.02);
		TestTrue(FString::Printf(TEXT("...and gets there in %.1f s"), Frames / 30.0f), Frames < 75);
	}
	return true;
}

namespace
{
	// the rig's tongue (Tools/serpent_rig.py report, model units x100): root, middle, fork; each bone's Y runs along it
	void RestTongue(FTransform (&B)[3], FVector& ForkLocal)
	{
		const FVector P[4] = { FVector(44.19, 0, 3.96), FVector(44.95, 0, 3.19), FVector(45.71, 0, 3.04), FVector(49.04, 0, 1.87) };
		for (int32 K = 0; K < 3; ++K)
		{
			B[K] = FTransform(FRotationMatrix::MakeFromYZ(P[K + 1] - P[K], FVector::UpVector).ToQuat(), P[K]);
		}
		ForkLocal = FVector(0, (P[3] - P[2]).Size(), 0);
	}

	FVector ForkTip(const FTransform (&B)[3], const FVector& ForkLocal)
	{
		return B[2].GetLocation() + B[2].GetRotation().RotateVector(ForkLocal);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaSerpentTongueTest, "Bakunawa.Serpent.TongueShot", SerpentTestFlags)
bool FBakunawaSerpentTongueTest::RunTest(const FString&)
{
	FTransform Rest[3];
	FVector ForkLocal;
	RestTongue(Rest, ForkLocal);
	const FVector Root = Rest[0].GetLocation();
	const FVector RestTip = ForkTip(Rest, ForkLocal);
	// targets ahead, up, down, off to the side; 20 to 30 m away at the game's 1.53 units per metre (cf. a kid 28 m off)
	for (const FVector& Off : { FVector(2000, 0, 0), FVector(1500, 300, -900), FVector(1200, -1500, 400), FVector(800, 900, -1400) })
	{
		const FVector Target = Root + Off;
		FTransform B[3] = { Rest[0], Rest[1], Rest[2] };
		SerpentPose::ShootTongue(B, ForkLocal, Target, 1, 1.0f);
		const FVector Tip = ForkTip(B, ForkLocal);
		TestTrue(FString::Printf(TEXT("the fork tip reaches %s (%.1f off)"), *Off.ToCompactString(), FVector::Dist(Tip, Target)),
			FVector::Dist(Tip, Target) < 0.01 * Off.Size());
		TestTrue(TEXT("...the root stays put"), B[0].GetLocation().Equals(Root, 1e-3));
		TestTrue(TEXT("...the root keeps its size"), B[0].GetScale3D().Equals(FVector::OneVector, 1e-4));
		TestTrue(TEXT("...the fork keeps its size"), B[2].GetScale3D().Equals(FVector::OneVector, 1e-4));
		TestTrue(TEXT("...the root segment keeps its length"),
			FMath::IsNearlyEqual(FVector::Dist(B[1].GetLocation(), Root), FVector::Dist(Rest[1].GetLocation(), Root), 1e-3));
		const FVector S1 = B[1].GetScale3D();
		TestTrue(FString::Printf(TEXT("...the middle stretches along itself (%.1fx)"), S1.Y), S1.Y > 5.0);
		TestTrue(FString::Printf(TEXT("...and thins, but stays a tongue (%.2f)"), S1.X), S1.X <= 1.0 && S1.X >= 0.5 && FMath::IsNearlyEqual(S1.X, S1.Z, 1e-4));

		// out and back: once it is out the tip runs on the line to the target, and never whips below it or the mouth
		const FVector Dir = Off.GetSafeNormal();
		const double Floor = FMath::Min3(Root.Z, Target.Z, RestTip.Z) - 1.0;
		double WorstOff = 0.0, Lowest = 1e9, LastT = -1.0;
		bool bMonotonic = true;
		for (float U = 0.0f; U <= 1.0001f; U += 0.02f)
		{
			FTransform C[3] = { Rest[0], Rest[1], Rest[2] };
			SerpentPose::ShootTongue(C, ForkLocal, Target, 1, U);
			const FVector P = ForkTip(C, ForkLocal);
			const double Along = (P - Root) | Dir;
			if (U >= 0.25f)
			{
				WorstOff = FMath::Max(WorstOff, ((P - Root) - Dir * Along).Size());
			}
			Lowest = FMath::Min(Lowest, P.Z);
			bMonotonic &= U < 0.25f || Along >= LastT - 1e-3;
			LastT = U < 0.25f ? LastT : Along;
		}
		TestTrue(FString::Printf(TEXT("...the tip flies straight (%.2f off the line)"), WorstOff), WorstOff < 0.5);
		TestTrue(FString::Printf(TEXT("...no whip below the mouth or the target (lowest %.1f, floor %.1f)"), Lowest, Floor), Lowest >= Floor);
		TestTrue(TEXT("...and further out as it goes"), bMonotonic);
	}
	FTransform B[3] = { Rest[0], Rest[1], Rest[2] };
	SerpentPose::ShootTongue(B, ForkLocal, Root + FVector(2000, 0, 0), 1, 0.0f);
	TestTrue(TEXT("in: the tongue rests in the jaw"), B[1].Equals(Rest[1], 1e-4) && B[2].Equals(Rest[2], 1e-4));
	return true;
}

#endif
