// Bot brains (main.gd: _plan_bots / _choose_plan / _bot_quick_actions / escape_point).
#include "BakunawaGame.h"
#include "Kid.h"
#include "Tune.h"
#include "VillageGeo.h"

FVector ABakunawaGame::BotTarget(const AKid* Kid) const
{
	const FPlan* Plan = Claims.Find(const_cast<AKid*>(Kid));
	return Plan ? Plan->Pos : Kid->GPos();
}

void ABakunawaGame::PlanBots()
{
	for (AKid* K : Kids)
	{
		if (K == Player && !K->bAuto)
		{
			continue;
		}
		if (K->SwimT >= 0.0f)
		{
			Claims.Remove(K);
			continue;
		}
		const FPlan P = ChoosePlan(K);
		Claims.Add(K, P);
	}
}

bool ABakunawaGame::Claimed(EPlanType Type, int32 Ref, const AKid* RefKid, const AKid* Except) const
{
	for (const TPair<TObjectPtr<AKid>, FPlan>& C : Claims)
	{
		if (C.Key != Except && C.Value.Type == Type && C.Value.Ref == Ref && C.Value.RefKid == RefKid)
		{
			return true;
		}
	}
	return false;
}

FPlan ABakunawaGame::ChoosePlan(AKid* K)
{
	const FVector P = K->GPos();
	// 1. a friend in the water: the closest dry bot goes
	for (AKid* S : Kids)
	{
		if (S->SwimT >= 0.0f && !Claimed(EPlanType::Pull, -1, S, K))
		{
			return { EPlanType::Pull, -1, S, VillageGeo::ClimbPoint(S->GPos()) };
		}
	}
	// 2. a torch that is leaving families in the dark
	int32 BestT = -1;
	double Bt = TNumericLimits<double>::Max();
	for (int32 I = 0; I < Torches.Num(); ++I)
	{
		const FTorch& T = Torches[I];
		if (T.bLit || Claimed(EPlanType::Torch, I, nullptr, K))
		{
			continue;
		}
		const double D = FVector::Dist(P, T.Pos);
		bool bMatters = false;
		for (const FVillager& V : Villagers)
		{
			if (V.bFrozen && FVector::Dist(V.Pos, T.Pos) < Tune::TORCH_LIGHT_R)
			{
				bMatters = true;
				break;
			}
		}
		if ((bMatters || D < 12.0) && D < Bt)
		{
			Bt = D;
			BestT = I;
		}
	}
	if (BestT >= 0)
	{
		return { EPlanType::Torch, BestT, nullptr, Torches[BestT].Pos + FVector(0, 0, -1.0) };
	}
	// 3. keep the house we are working on, else the nearest unclaimed sleeping one
	if (const FPlan* Cur = Claims.Find(K))
	{
		if (Cur->Type == EPlanType::House && Houses[Cur->Ref].State != EHouseState::Awake)
		{
			return *Cur;
		}
	}
	int32 BestH = -1;
	double Bh = TNumericLimits<double>::Max();
	for (int32 I = 0; I < Houses.Num(); ++I)
	{
		const FHouse& H = Houses[I];
		if (H.State == EHouseState::Awake || Claimed(EPlanType::House, I, nullptr, K))
		{
			continue;
		}
		const double D = FVector::Dist(P, H.Door);
		if (D < Bh)
		{
			Bh = D;
			BestH = I;
		}
	}
	if (BestH >= 0)
	{
		const FVector Side(FMath::FRandRange(-1.2f, 1.2f), 0, FMath::FRandRange(-0.6f, 0.6f));
		return { EPlanType::House, BestH, nullptr, Houses[BestH].Door + Side };
	}
	// 4. everyone's awake: bang on the shore
	// 4. nothing to wake: ring the bell. Each kid its own spot around it, clear of the frame's posts (along X)
	const int32 I = FMath::Max(0, Kids.IndexOfByKey(K));
	return { EPlanType::Idle, -1, nullptr, Tune::BELL_POS + FVector(I % 2 == 0 ? -0.8 : 0.8, 0, I < 2 ? 1.6 : -1.6) };
}

void ABakunawaGame::BotQuickActions(float Dt)
{
	for (AKid* K : Kids)
	{
		if (K == Player && !K->bAuto)
		{
			continue;
		}
		if (Mode == EPlayMode::Day && K != Player)
		{
			continue;   // the day's pulls and torches are the player's tasks
		}
		if (K->SwimT >= 0.0f || K->KnockT > 0.0f)
		{
			continue;
		}
		float& Cd = ActCd.FindOrAdd(K);
		Cd -= Dt;
		if (Cd > 0.0f)
		{
			continue;
		}
		if (AKid* Sw = SwimmerNear(K))
		{
			Cd = 0.4f;
			Pull(Sw, K);
			continue;
		}
		const int32 Tc = UnlitTorchNear(K->GPos());
		if (Tc >= 0)
		{
			Cd = 0.4f;
			Relight(Tc, K);
		}
	}
}

TOptional<FVector> ABakunawaGame::EscapePoint(const AKid* Kid) const
{
	const FVector P = Kid->GPos();
	for (const FHazard& H : Hazards)
	{
		if (H.T < Kid->React)
		{
			continue;
		}
		if (H.Kind == EHazardKind::Slam && H.T < Tune::SLAM_TELE)
		{
			const FVector V(P.X - H.C.X, 0, P.Z - H.C.Z);
			if (V.Size() < Tune::SLAM_R + 0.8)
			{
				const FVector Dir = V.Size() > 0.3 ? V.GetSafeNormal() : FVector(1, 0, 0);
				FVector Out = H.C + Dir * (Tune::SLAM_R + 2.5);
				if (P.Z > 0.5)
				{
					Out.Z = FMath::Clamp(Out.Z, 1.6, 34.0);
					Out.X = FMath::Clamp(Out.X, -40.0, 40.0);
				}
				return Out;
			}
		}
		else if (H.Kind == EHazardKind::Tongue && H.Kid == Kid && H.T >= Tune::TONGUE_TRACK + Kid->React
			&& H.T < Tune::TONGUE_TRACK + Tune::TONGUE_LOCK)
		{
			FVector Out2 = P + H.Run * 6.0;
			if (P.Z > 0.5)
			{
				Out2.Z = FMath::Clamp(Out2.Z, 1.6, 34.0);
				Out2.X = FMath::Clamp(Out2.X, -40.0, 40.0);
			}
			return Out2;
		}
	}
	return {};
}
