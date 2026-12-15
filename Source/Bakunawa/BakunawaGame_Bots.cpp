// Bot brains (main.gd: _plan_bots / _choose_plan / _bot_quick_actions / escape_point).
#include "BakunawaGame.h"
#include "Kid.h"
#include "Tune.h"
#include "VillageGeo.h"

namespace
{
	/** Where to stand to help someone at At up: 1 m from them, on the side Helper comes from (Godot ground plane). */
	FVector BesideOf(const FVector& At, const FVector& Helper)
	{
		FVector D(Helper.X - At.X, 0.0, Helper.Z - At.Z);
		D = D.Size() > 1e-3 ? D / D.Size() : FVector(1, 0, 0);
		return FVector(At.X, 0.0, At.Z) + D * 1.0;
	}
}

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
		if (K->Hurt.bOn)
		{
			Claims.Remove(K);   // down hurt: no plan until someone helps them up
			continue;
		}
		const FPlan P = (K == Player && PlayerStyle == TEXT("guide")) ? PlayerPlan(K) : ChoosePlan(K);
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
	// 2. a friend down hurt (the night village): the closest free bot goes to help them up
	for (AKid* S : Kids)
	{
		if (S != K && S->Hurt.bOn && !Claimed(EPlanType::Heal, -1, S, K))
		{
			const FVector At = S->GPos();
			return { EPlanType::Heal, -1, S, BesideOf(At, P) };
		}
	}
	// 3. a torch that is leaving families in the dark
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
	// 4. a villager down hurt within FRIEND_HEAL_R (the night village). Only you wake houses now: the villagers open their
	// doors to Lola's grandchild, so your friends heal, relight and ring the bell
	int32 BestV = -1;
	double Bv = Tune::FRIEND_HEAL_R;
	for (int32 I = 0; I < Villagers.Num(); ++I)
	{
		const FVillager& V = Villagers[I];
		const double D = FlatDist(P, V.Pos);
		if (V.State == EVillagerState::Injured && D < Bv && !Claimed(EPlanType::Heal, I, nullptr, K))
		{
			Bv = D;
			BestV = I;
		}
	}
	if (BestV >= 0)
	{
		const FVector At = Villagers[BestV].Pos;
		return { EPlanType::Heal, BestV, nullptr, BesideOf(At, P) };
	}
	// 5. ring the bell. Each kid its own spot around it, clear of the frame's posts (along X)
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
		if (K->SwimT >= 0.0f || K->KnockT > 0.0f || K->Hurt.bOn)
		{
			continue;   // down hurt: no pulls, no torches until someone helps them up
		}
		float& Cd = ActCd.FindOrAdd(K);
		Cd -= Dt;
		if (Cd > 0.0f)
		{
			continue;
		}
		if (PullNear(K))
		{
			Cd = 0.4f;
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
		if (H.Kind == EHazardKind::Slam && H.T < Tune::SLAM_TELE && H.T >= Kid->SlamReact)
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
