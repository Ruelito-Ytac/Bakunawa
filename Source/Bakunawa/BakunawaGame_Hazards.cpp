// The serpent's attacks (main.gd: _slam / _roar / _tongue / _update_hazards and friends).
#include "BakunawaGame.h"
#include "Look.h"
#include "BakunawaHUD.h"
#include "Kid.h"
#include "Serpent.h"
#include "Shapes.h"
#include "Tune.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NiagaraComponent.h"

UStaticMeshComponent* ABakunawaGame::HazardDisc(const FVector& PosG, FHazard& H)
{
	// brighter than the door rings: these are the night's warnings
	H.Ring.Glow = GroundGlow * 1.7f;
	H.Mat = Shapes::RingMat(this, H.Ring);
	UStaticMeshComponent* D = Shapes::RingDisc(this, nullptr, PosG, H.Ring.Radius, H.Mat);
	D->SetTranslucentSortPriority(10);
	return D;
}

// The attack circles (2026-12-15 fix list: "the red circles yellow circles ... please improve that"): soft rings whose
// inside fills toward the edge as the hit comes, pulsing faster at the end.
static void SlamRing(Shapes::FRing& R)
{
	R.Color = FLinearColor(1.0f, 0.1f, 0.06f);   // Lola says "the red circle"
	R.Radius = Tune::SLAM_R;
	R.Width = 0.24f;
	R.Soft = 0.05f;
	R.FillAlpha = 0.3f;
	R.Halo = 0.18f;
}

static void RoarRing(Shapes::FRing& R)
{
	R.Color = FLinearColor(0.72f, 0.38f, 1.0f);
	R.Radius = Tune::ROAR_DARK_R;
	R.Width = 0.3f;
	R.Soft = 0.06f;
	R.Dashes = 40.0f;
	R.DashFill = 0.6f;
	R.Spin = -0.05f;
	R.FillAlpha = 0.1f;
	R.Halo = 0.1f;
}

static void TongueRing(Shapes::FRing& R, bool bLocked)
{
	R.Color = bLocked ? FLinearColor(1.0f, 0.22f, 0.1f) : FLinearColor(1.0f, 0.85f, 0.25f);
	R.Radius = Tune::TONGUE_R;
	R.Width = 0.16f;
	R.Soft = 0.035f;
	R.Dashes = bLocked ? 0.0f : 8.0f;   // a turning sight while it aims, a solid ring once it has you
	R.DashFill = 0.6f;
	R.Spin = 0.5f;
	R.FillAlpha = bLocked ? 0.4f : 0.0f;
	R.Halo = 0.2f;
}

static void UpdateRing(FHazard& H, float Alpha, float Fill)
{
	H.Ring.Alpha = Alpha;
	H.Ring.Fill = Fill;
	Shapes::SetRing(H.Mat, H.Ring);
}

void ABakunawaGame::Slam()
{
	NightTip(ETip::Slam);
	FVector C = FVector::ZeroVector;
	const float R = FMath::FRand();
	TArray<const FVillager*> Crowd;
	for (const FVillager& V : Villagers)
	{
		if (V.State == EVillagerState::Banging)
		{
			Crowd.Add(&V);
		}
	}
	if (R < 0.45f && Crowd.Num() > 0)
	{
		C = Crowd[FMath::RandRange(0, Crowd.Num() - 1)]->Pos;
	}
	else if (R < 0.8f && Player->SwimT < 0.0f)
	{
		C = Player->GPos();
	}
	else
	{
		C = Houses[FMath::RandRange(0, Houses.Num() - 1)].Door;
	}
	SlamAt(C);
}

void ABakunawaGame::SlamAt(FVector C)
{
	C.Y = 0.0;
	// the Bakunawa's own tail comes out of the sea and lands here after SLAM_TELE (SerpentPose); a spot past its
	// reach (only the village's far back corners) moves toward the sea, its circle still over the spot
	C = Serpent->StartSlam(C);
	FHazard H;
	H.Kind = EHazardKind::Slam;
	H.C = C;
	SlamRing(H.Ring);
	H.Disc = HazardDisc(C + FVector(0, 0.06, 0), H);
	Hazards.Add(H);
	Dbg.Slams += 1;
	// the night village (2026-12-15): villagers in the circle see it and run out of it, each after a moment
	for (FVillager& V : Villagers)
	{
		const bool bUp = V.State == EVillagerState::Banging || V.State == EVillagerState::Walking || V.State == EVillagerState::Dodging;
		if (!bUp || !Village::ShouldDodge(V.Pos, C, V.bFrozen, false))
		{
			continue;
		}
		if (V.Spot >= 0)
		{
			Spots[V.Spot].bTaken = false;
			V.Spot = -1;
		}
		const float A = FMath::FRandRange(0.0f, 2.0f * PI);
		V.DodgeTo = Village::DodgeTarget(V.Pos, C, FVector(FMath::Cos(A), 0, FMath::Sin(A)));
		V.DodgeC = C;
		V.DodgeUntil = Clock + Tune::SLAM_TELE;
		V.ReactT = V.State == EVillagerState::Dodging ? 0.0f : Village::ReactDelay(FMath::FRand());
		V.State = EVillagerState::Dodging;
		V.bDrifting = false;
	}
	if (FVector::Dist(Player->GPos(), C) < 22.0)
	{
		Banner(TEXT("TAIL SLAM! Get out of the red circle!"), FLinearColor(1.0f, 0.45f, 0.35f));
	}
}

void ABakunawaGame::Roar()
{
	NightTip(ETip::Roar);
	TArray<int32> Lit;
	for (int32 I = 0; I < Torches.Num(); ++I)
	{
		if (Torches[I].bLit)
		{
			Lit.Add(I);
		}
	}
	if (Lit.Num() == 0)
	{
		return;
	}
	int32 Target = Lit[FMath::RandRange(0, Lit.Num() - 1)];
	if (FMath::FRand() < 0.5f)
	{
		double Bd = TNumericLimits<double>::Max();
		for (int32 I : Lit)
		{
			const double D = FVector::Dist(Torches[I].Pos, Player->GPos());
			if (D < Bd)
			{
				Bd = D;
				Target = I;
			}
		}
	}
	FHazard H;
	H.Kind = EHazardKind::Roar;
	H.C = Torches[Target].Pos;
	RoarRing(H.Ring);
	H.Disc = HazardDisc(H.C + FVector(0, 0.05, 0), H);
	Hazards.Add(H);
	Serpent->RoarT = float(Tune::ROAR_TELE + 1.0);
	Dbg.Roars += 1;
	PlayAt(SRoar, FVector(0, 10, -50), 6.0f);
	Banner(TEXT("ROAR! The torches are going out — relight them (click near a torch)"), FLinearColor(0.85f, 0.6f, 1.0f), 3.6f);
}

void ABakunawaGame::Tongue()
{
	NightTip(ETip::Tongue);
	AKid* Target = Player;
	TArray<AKid*> Dry;
	for (AKid* K : Kids)
	{
		if (K->SwimT < 0.0f)
		{
			Dry.Add(K);
		}
	}
	if (Dry.Num() == 0)
	{
		return;
	}
	if (FMath::FRand() > 0.6f || Player->SwimT >= 0.0f)
	{
		Target = Dry[FMath::RandRange(0, Dry.Num() - 1)];
	}
	const float Ang = FMath::FRandRange(-PI, PI);
	FHazard H;
	H.Kind = EHazardKind::Tongue;
	H.Kid = Target;
	H.C = Target->GPos();
	TongueRing(H.Ring, false);
	H.Disc = HazardDisc(H.C + FVector(0, 0.07, 0), H);
	H.Run = FVector(FMath::Sin(Ang), 0, FMath::Cos(Ang));
	Hazards.Add(H);
	Dbg.Tongues += 1;
	if (Target == Player)
	{
		Banner(TEXT("The TONGUE is aiming at YOU — keep moving!"), FLinearColor(1.0f, 0.85f, 0.3f));
	}
}

void ABakunawaGame::UpdateHazards(float Dt)
{
	for (int32 I = Hazards.Num() - 1; I >= 0; --I)
	{
		if (!Hazards.IsValidIndex(I))
		{
			continue;   // ClearHazards ran inside this loop (a CALL or the end)
		}
		FHazard& H = Hazards[I];
		H.T += Dt;
		switch (H.Kind)
		{
		case EHazardKind::Slam:
			if (H.T < Tune::SLAM_TELE)
			{
				const float U = float(H.T / Tune::SLAM_TELE);
				UpdateRing(H, 0.8f + 0.2f * FMath::Sin(float(H.T) * (10.0f + 16.0f * U)), U);
			}
			else if (!H.bDone)
			{
				H.bDone = true;
				SlamHit(H);
			}
			else if (H.T > Tune::SLAM_TELE + 0.7)
			{
				RemoveHazard(I);
			}
			else
			{
				UpdateRing(H, FMath::Max(0.0f, 1.0f - float(H.T - Tune::SLAM_TELE) / 0.7f), 1.0f);
			}
			break;
		case EHazardKind::Roar:
			if (H.T < Tune::ROAR_TELE)
			{
				const float U = float(H.T / Tune::ROAR_TELE);
				UpdateRing(H, 0.75f + 0.25f * FMath::Sin(float(H.T) * (8.0f + 10.0f * U)), U);
			}
			else if (!H.bDone)
			{
				H.bDone = true;
				for (FTorch& T : Torches)
				{
					if (T.bLit && FlatDist(T.Pos, H.C) < Tune::ROAR_DARK_R)
					{
						Douse(T);
						Dbg.Doused += 1;
					}
				}
				UpdateFrozen();
			}
			else if (H.T > Tune::ROAR_TELE + 0.5)
			{
				RemoveHazard(I);
			}
			else
			{
				UpdateRing(H, FMath::Max(0.0f, 1.0f - float(H.T - Tune::ROAR_TELE) / 0.5f), 1.0f);
			}
			break;
		case EHazardKind::Tongue:
			if (H.T < Tune::TONGUE_TRACK)
			{
				const FVector Kp = H.Kid->GPos();
				H.C = FVector(Kp.X, 0, Kp.Z);
				H.Disc->SetWorldLocation(G2U(H.C + FVector(0, 0.07, 0)));
				Serpent->TongueTarget = H.C + FVector(0, 1.0, 0);   // the head follows the kid, its tongue flicking
				Serpent->AimT = 0.2f;
			}
			else if (H.T < Tune::TONGUE_TRACK + Tune::TONGUE_LOCK)
			{
				Serpent->AimT = 0.2f;
				TongueRing(H.Ring, true);
				UpdateRing(H, 0.8f + 0.2f * FMath::Sin(float(H.T) * 30.0f), float((H.T - Tune::TONGUE_TRACK) / Tune::TONGUE_LOCK));
			}
			else if (!H.bDone)
			{
				H.bDone = true;
				Serpent->TongueTarget = H.C + FVector(0, 1.0, 0);
				Serpent->TongueT = 0.45f;
				for (AKid* K : Kids)
				{
					if (K->SwimT < 0.0f && FlatDist(K->GPos(), H.C) < Tune::TONGUE_R)
					{
						Grab(K);
					}
				}
			}
			else if (H.T > Tune::TONGUE_TRACK + Tune::TONGUE_LOCK + 0.45)
			{
				RemoveHazard(I);
			}
			break;
		}
	}
}

void ABakunawaGame::SlamHit(FHazard& H)
{
	int32 Hurt = 0;
	PlayAt(SSplash, H.C, 6.0f);
	PlayAt(SMortar, H.C, 8.0f);
	if (UNiagaraComponent* C = Fx(Look::FxShockwave, H.C + FVector(0, 0.05, 0), Tune::SLAM_R / 2.0f))
	{
		for (const TCHAR* Off : Look::FxShockwaveOff)
		{
			C->SetEmitterEnable(FName(Off), false);   // before its first tick: those parts never spawn
		}
	}
	for (AKid* K : Kids)
	{
		if (K->SwimT >= 0.0f)
		{
			continue;
		}
		const FVector KP = K->GPos();
		const FVector V(KP.X - H.C.X, 0, KP.Z - H.C.Z);
		if (V.Size() < Tune::SLAM_R)
		{
			FVector Dir = V.Size() > 0.3 ? V.GetSafeNormal()
				: FVector(FMath::FRandRange(-1.0f, 1.0f), 0, FMath::FRandRange(-1.0f, 1.0f)).GetSafeNormal();
			if (H.C.Z < 7.0)
			{
				Dir = (Dir + FVector(0, 0, -1.2)).GetSafeNormal();   // near the shore: into the sea
			}
			K->Knock(Dir * 10.0 + FVector(0, 6.0, 0));
			// the night village (2026-12-15): a friend caught by the tail is hurt where they land (a knock into the sea
			// clears it: swimming out is the trouble then). You are only knocked: never stuck waiting
			if (K != Player && !K->Hurt.bOn)
			{
				Village::Hurt(K->Hurt);
				Stats.Injured += 1;
				Hurt += 1;
			}
		}
	}
	// villagers still inside when the tail lands are hurt; the ones who ran out of it made it. Families no longer run
	// home: a woken house stays awake all night
	for (FVillager& V : Villagers)
	{
		const bool bUp = V.State == EVillagerState::Banging || V.State == EVillagerState::Walking || V.State == EVillagerState::Dodging;
		if (!bUp)
		{
			continue;
		}
		if (Village::Caught(V.Pos, H.C))
		{
			HurtVillager(V);
			Stats.Caught += 1;
			Hurt += 1;
		}
		else if (V.State == EVillagerState::Dodging && V.DodgeC.Equals(H.C))
		{
			Stats.Dodged += 1;
		}
	}
	if (Hurt > 0)
	{
		NightTip(ETip::Hurt);
		if (FVector::Dist(Player->GPos(), H.C) < 30.0)
		{
			if (ABakunawaHUD* Hd = Hud())
			{
				Hd->Pop(FString::Printf(TEXT("%d sugatan! · %d hurt!"), Hurt, Hurt), FLinearColor(1.0f, 0.6f, 0.4f));
			}
		}
	}
}

void ABakunawaGame::ScareHome(FHouse& House)
{
	for (int32 Vi : House.Fam)
	{
		FVillager& V = Villagers[Vi];
		if (V.Spot >= 0)
		{
			Spots[V.Spot].bTaken = false;
			V.Spot = -1;
		}
		V.State = EVillagerState::Fleeing;
		V.bFrozen = false;
		Labels[V.Mark].bVisible = false;
	}
	House.State = EHouseState::Light;
	House.Progress = 0.0f;
	House.Need = Tune::LIGHT_SLEEP_NEED;
	Shapes::SetEmissive(House.Win, FLinearColor::Black, 0.0f);
	Shapes::SetColor(House.Win, FLinearColor(0.05f, 0.05f, 0.06f));
	if (House.WinLight)
	{
		House.WinLight->SetVisibility(false);
	}
	HouseLabel(House);
}

void ABakunawaGame::Grab(AKid* K)
{
	const FVector P = K->GPos();
	FVector To(FMath::Clamp(P.X, -40.0, 40.0), 0, -4.5);
	for (float Dx : Tune::DOCK_XS)
	{
		if (FMath::Abs(P.X - Dx) < 5.5)
		{
			To.X = Dx + (P.X >= Dx ? 7.0 : -7.0);
			To.Z = FMath::Clamp(P.Z, -18.0, -3.0);
		}
	}
	K->FlingTo(To);
	Dbg.Grabbed += 1;
	if (K == Player)
	{
		Banner(TEXT("The tongue threw you into the sea! Swim back — a friend can pull you out"), FLinearColor(0.6f, 0.85f, 1.0f), 3.6f);
	}
}

void ABakunawaGame::RemoveHazard(int32 Index)
{
	FHazard& H = Hazards[Index];
	if (H.Disc)
	{
		H.Disc->DestroyComponent();
	}
	Hazards.RemoveAt(Index);
}

void ABakunawaGame::ClearHazards()
{
	while (Hazards.Num() > 0)
	{
		RemoveHazard(Hazards.Num() - 1);
	}
}
