// The living village at night (docs/superpowers/specs/2026-12-15-night-village-design.md): injuries from tail slams,
// healing on the beat, people getting up by themselves. The rules live in Village.h; this wires them to the match.
#include "BakunawaGame.h"
#include "BakunawaHUD.h"
#include "Kid.h"
#include "Look.h"
#include "Tune.h"
#include "VillageGeo.h"
#include "Components/PointLightComponent.h"

namespace
{
	FString HurtText(int32 Pips)
	{
		return FString::Printf(TEXT("Sugatan %d/%d"), Pips, Tune::HEAL_HITS);
	}
}

bool ABakunawaGame::KidInjured(const AKid* K) const
{
	return K && K->Hurt.bOn;
}

int32 ABakunawaGame::ActiveKids() const
{
	TArray<bool, TInlineAllocator<4>> Dry, Hurt;
	for (const AKid* K : Kids)
	{
		Dry.Add(K->SwimT < 0.0f);
		Hurt.Add(K->Hurt.bOn);
	}
	return Village::ActiveCount(Dry, Hurt);
}

TArray<FVector> ABakunawaGame::InjuredFor(const AKid* Kid) const
{
	TArray<FVector> Out;
	if (Mode == EPlayMode::Day)
	{
		return Out;
	}
	for (const FVillager& V : Villagers)
	{
		if (V.State == EVillagerState::Injured)
		{
			Out.Add(V.Pos);
		}
	}
	for (const AKid* K : Kids)
	{
		if (K != Kid && K->Hurt.bOn)
		{
			Out.Add(K->GPos());
		}
	}
	return Out;
}

const Village::FInjury* ABakunawaGame::InjuryNear(const FVector& P, const AKid* Except) const
{
	if (Mode == EPlayMode::Day)
	{
		return nullptr;
	}
	const Village::FInjury* Best = nullptr;
	float Bd = Tune::HEAL_R;
	for (const FVillager& V : Villagers)
	{
		const float D = FlatDist(V.Pos, P);
		if (V.State == EVillagerState::Injured && D <= Bd)
		{
			Bd = D;
			Best = &V.Hurt;
		}
	}
	for (const AKid* K : Kids)
	{
		const float D = FlatDist(K->GPos(), P);
		if (K != Except && K->Hurt.bOn && D <= Bd)
		{
			Bd = D;
			Best = &K->Hurt;
		}
	}
	return Best;
}

void ABakunawaGame::HurtVillager(FVillager& V)
{
	if (V.Spot >= 0)
	{
		Spots[V.Spot].bTaken = false;
		V.Spot = -1;
	}
	V.State = EVillagerState::Injured;
	V.bFrozen = false;
	V.bDrifting = false;
	Village::Hurt(V.Hurt);
	Labels[V.Mark].bVisible = false;
	if (V.HurtMark < 0)
	{
		V.HurtMark = AddLabel(HurtText(0), FVector(0, V.Tall + 0.3f, 0), FLinearColor(1.0f, 0.5f, 0.42f), 70, false, ELabelStyle::Alert);
		Labels[V.HurtMark].Follow = V.Node;
	}
	Labels[V.HurtMark].Text = HurtText(0);
	Labels[V.HurtMark].bVisible = true;
	Stats.Injured += 1;
}

void ABakunawaGame::GetUp(FVillager& V, AKid* Healer)
{
	V.Hurt = Village::FInjury();
	if (V.HurtMark >= 0)
	{
		Labels[V.HurtMark].bVisible = false;
	}
	// back to drumming: a free spot near where they fell, else the nearest free one
	TArray<FVector> Pos;
	TArray<bool> Taken;
	for (const FSpot& S : Spots)
	{
		Pos.Add(S.Pos);
		Taken.Add(S.bTaken);
	}
	int32 Si = Village::PickSpot(Pos, Taken, V.Pos, Tune::DRIFT_R, FMath::FRand());
	if (Si >= 0)
	{
		Spots[Si].bTaken = true;
	}
	else
	{
		Si = FreeSpot(V.Pos);
	}
	V.Spot = Si;
	V.State = EVillagerState::Walking;
	V.bDrifting = false;
	Fx(Look::FxHealBuff, V.Pos, Healer ? 0.42f : 0.32f);   // at 1.0 it filled a quarter of the screen near the camera
	if (!Healer)
	{
		Stats.SelfHealed += 1;
	}
}

void ABakunawaGame::GetUpKid(AKid* K, AKid* Healer)
{
	K->Hurt = Village::FInjury();
	const int32 I = Kids.IndexOfByKey(K);
	if (KidHurtLabels.IsValidIndex(I))
	{
		Labels[KidHurtLabels[I]].bVisible = false;
	}
	Fx(Look::FxHealBuff, K->GPos(), Healer ? 0.42f : 0.32f);
	if (!Healer)
	{
		Stats.SelfHealed += 1;
	}
}

void ABakunawaGame::HealNear(AKid* Healer)
{
	if (Mode == EPlayMode::Day || !Healer)
	{
		return;
	}
	const FVector P = Healer->GPos();
	FVillager* BestV = nullptr;
	AKid* BestK = nullptr;
	float Bd = Tune::HEAL_R;
	for (FVillager& V : Villagers)
	{
		const float D = FlatDist(V.Pos, P);
		if (V.State == EVillagerState::Injured && D <= Bd)
		{
			Bd = D;
			BestV = &V;
		}
	}
	for (AKid* K : Kids)
	{
		const float D = FlatDist(K->GPos(), P);
		if (K != Healer && K->Hurt.bOn && D <= Bd)
		{
			Bd = D;
			BestK = K;
			BestV = nullptr;
		}
	}
	if (!BestV && !BestK)
	{
		return;
	}
	Village::FInjury& I = BestV ? BestV->Hurt : BestK->Hurt;
	const FVector At = BestV ? BestV->Pos : BestK->GPos();
	const bool bUp = Village::HealHit(I);
	if (!bUp)
	{
		if (BestV && BestV->HurtMark >= 0)
		{
			Labels[BestV->HurtMark].Text = HurtText(I.Pips);
		}
		const int32 Ki = BestK ? Kids.IndexOfByKey(BestK) : INDEX_NONE;
		if (KidHurtLabels.IsValidIndex(Ki))
		{
			Labels[KidHurtLabels[Ki]].Text = HurtText(I.Pips);
		}
		Fx(Look::FxHealAura, At, 0.4f, 1.6f);   // the first good beat: a healing glow until the second
		return;
	}
	if (BestV)
	{
		GetUp(*BestV, Healer);
	}
	else
	{
		GetUpKid(BestK, Healer);
	}
	if (Healer == Player)
	{
		Stats.HealedByPlayer += 1;
		if (ABakunawaHUD* Hd = Hud())
		{
			Hd->Pop(TEXT("GALING! · HEALED!"), FLinearColor(0.6f, 1.0f, 0.7f));
		}
	}
	else
	{
		Stats.HealedByFriends += 1;
	}
	NightTip(ETip::Healed);
}

void ABakunawaGame::UpdateInjuries(float Dt)
{
	for (FVillager& V : Villagers)
	{
		if (V.State != EVillagerState::Injured)
		{
			continue;
		}
		Stats.MaxHurtT = FMath::Max(Stats.MaxHurtT, V.Hurt.T + Dt);
		if (Village::TickInjury(V.Hurt, Dt))
		{
			GetUp(V, nullptr);
		}
	}
	for (int32 I = 0; I < Kids.Num(); ++I)
	{
		AKid* K = Kids[I];
		while (KidHurtLabels.Num() <= I)
		{
			const int32 Li = AddLabel(HurtText(0), FVector(0, 2.3, 0), FLinearColor(1.0f, 0.5f, 0.42f), 70, false, ELabelStyle::Alert);
			Labels[Li].Follow = Kids[KidHurtLabels.Num()]->GetRootComponent();
			Labels[Li].bVisible = false;
			KidHurtLabels.Add(Li);
		}
		FWorldLabel& L = Labels[KidHurtLabels[I]];
		L.bVisible = K->Hurt.bOn;
		if (!K->Hurt.bOn)
		{
			continue;
		}
		Stats.MaxHurtT = FMath::Max(Stats.MaxHurtT, K->Hurt.T + Dt);
		if (Village::TickInjury(K->Hurt, Dt))
		{
			GetUpKid(K, nullptr);
		}
	}
}

// ------------------------------------------------------------------ night guidance

void ABakunawaGame::UpdateGuide()
{
	if (Mode == EPlayMode::Day || Mode == EPlayMode::Menu || !Player)
	{
		return;
	}
	const FVector Pg = Player->GPos();
	Guide::FGuideIn In;
	In.bCall = State == EMatchState::Call;
	In.bBite = (State == EMatchState::Rise || State == EMatchState::Bite) && !bOver;
	In.Houses = Houses.Num();
	In.Target = WakeTarget;
	// the grill's wakeall player wakes every house whatever the moon does (a strategy, not Lola's advice)
	In.Eaten = Sim == TEXT("wakeall") ? 0.0f : Eaten;
	// latched: once the moon passed GUIDE_BELL_EATEN it stays bell-first (the lead pushes it back under: it flapped)
	bBellFirst |= In.bBite && In.Eaten >= Tune::GUIDE_BELL_EATEN;
	In.bBellFirst = bBellFirst;
	In.PlayerG = Pg;
	In.bAtBell = AtBell(Player);
	// the nearest sleeping door
	GuideHouse = -1;
	float Bd = TNumericLimits<float>::Max();
	for (int32 I = 0; I < Houses.Num(); ++I)
	{
		const FHouse& H = Houses[I];
		In.Awake += H.State == EHouseState::Awake ? 1 : 0;
		const float D = FlatDist(Pg, H.Door);
		if (H.State != EHouseState::Awake && D < Bd)
		{
			Bd = D;
			GuideHouse = I;
		}
	}
	In.bWakeDoor = GuideHouse >= 0;
	In.WakeDoorG = GuideHouse >= 0 ? Houses[GuideHouse].Door : FVector::ZeroVector;
	// the nearest person down hurt
	GuideVillager = -1;
	GuideKid = nullptr;
	Bd = TNumericLimits<float>::Max();
	for (int32 I = 0; I < Villagers.Num(); ++I)
	{
		const float D = FlatDist(Pg, Villagers[I].Pos);
		if (Villagers[I].State == EVillagerState::Injured && D < Bd)
		{
			Bd = D;
			GuideVillager = I;
		}
	}
	for (AKid* K : Kids)
	{
		const float D = FlatDist(Pg, K->GPos());
		if (K != Player && K->Hurt.bOn && D < Bd)
		{
			Bd = D;
			GuideKid = K;
			GuideVillager = -1;
		}
	}
	In.bInjured = GuideVillager >= 0 || GuideKid;
	In.InjuredDist = In.bInjured ? Bd : 0.0f;
	In.InjuredG = GuideKid ? GuideKid->GPos() : GuideVillager >= 0 ? Villagers[GuideVillager].Pos : FVector::ZeroVector;
	In.InjuredName = GuideKid ? GuideKid->KidName : FString(TEXT("Kapitbahay"));
	// the nearest unlit torch that leaves a family frozen in the dark
	GuideTorch = -1;
	Bd = TNumericLimits<float>::Max();
	for (int32 I = 0; I < Torches.Num(); ++I)
	{
		const FTorch& T = Torches[I];
		if (T.bLit)
		{
			continue;
		}
		bool bMatters = false;
		for (const FVillager& V : Villagers)
		{
			bMatters |= V.bFrozen && FlatDist(V.Pos, T.Pos) < Tune::TORCH_LIGHT_R;
		}
		const float D = FlatDist(Pg, T.Pos);
		if (bMatters && D < Bd)
		{
			Bd = D;
			GuideTorch = I;
		}
	}
	In.bFrozenTorch = GuideTorch >= 0;
	In.TorchDist = In.bFrozenTorch ? Bd : 0.0f;
	In.TorchG = In.bFrozenTorch ? Torches[GuideTorch].Pos : FVector::ZeroVector;

	const Guide::EGuide Shown = Guide::Hold(GuideHold, Guide::Pick(In), In, Clock);
	GuideNow = Guide::Describe(Shown, In);
	switch (Guide::BellTip(Shown, In))
	{
	case Guide::EBellTip::Awake: NightTip(ETip::GoBell); break;     // "the village is awake": only when it is
	case Guide::EBellTip::Moon: NightTip(ETip::MoonBell); break;    // the moon sent you early: Lola says why
	default: break;
	}
	if (ABakunawaHUD* H = Hud())
	{
		H->Objective = GuideNow.Objective;
		H->bMarker = GuideNow.bMarker;
		H->MarkerG = GuideNow.MarkerG;
		H->MarkerLabel = GuideNow.MarkerLabel;
		H->bMarkerReach = GuideNow.bReach;
	}
	// the bell is the goal: its ring brightens and beats, a warm light fades in over it
	const bool bBellGoal = Shown == Guide::EGuide::GoBell || Shown == Guide::EGuide::RingBell;
	BellGlowK = FMath::FInterpTo(BellGlowK, bBellGoal ? 1.0f : 0.0f, GetWorld()->GetDeltaSeconds(), 3.0f);
	if (BellRingMat)
	{
		Shapes::FRing R;
		R.Color = FLinearColor(1.0f, 0.8f, 0.4f);
		R.Radius = 2.6f;
		R.Width = FMath::Lerp(0.07f, 0.12f, BellGlowK);
		R.Alpha = FMath::Lerp(0.7f, 0.9f + 0.1f * BeatFlash, BellGlowK);
		R.Halo = FMath::Lerp(0.1f, 0.22f + 0.08f * BeatFlash, BellGlowK);
		R.Glow = GroundGlow * FMath::Lerp(1.0f, 1.6f, BellGlowK);
		Shapes::SetRing(BellRingMat, R);
	}
	if (BellGlow)
	{
		BellGlow->SetIntensity(6000.0f * BellGlowK);
	}
}

FPlan ABakunawaGame::PlayerPlan(AKid* K)
{
	// a friend in the sea first (nobody else free to pull them), then whatever the guidance says
	for (AKid* S : Kids)
	{
		if (S->SwimT >= 0.0f && !Claimed(EPlanType::Pull, -1, S, K))
		{
			return { EPlanType::Pull, -1, S, VillageGeo::ClimbPoint(S->GPos()) };
		}
	}
	const FVector P = K->GPos();
	auto Beside = [&P](const FVector& At)
	{
		FVector D(P.X - At.X, 0.0, P.Z - At.Z);
		D = D.Size() > 1e-3 ? D / D.Size() : FVector(1, 0, 0);
		return FVector(At.X, 0.0, At.Z) + D * 1.0;
	};
	switch (GuideNow.Kind)
	{
	case Guide::EGuide::Heal:
		if (GuideKid)
		{
			return { EPlanType::Heal, -1, GuideKid, Beside(GuideKid->GPos()) };
		}
		if (GuideVillager >= 0)
		{
			return { EPlanType::Heal, GuideVillager, nullptr, Beside(Villagers[GuideVillager].Pos) };
		}
		break;
	case Guide::EGuide::Torch:
		if (GuideTorch >= 0)
		{
			return { EPlanType::Torch, GuideTorch, nullptr, Torches[GuideTorch].Pos + FVector(0, 0, -1.0) };
		}
		break;
	case Guide::EGuide::Wake:
		if (GuideHouse >= 0)
		{
			if (const FPlan* Cur = Claims.Find(K))
			{
				if (Cur->Type == EPlanType::House && Cur->Ref == GuideHouse)
				{
					return *Cur;   // keep the spot by the door
				}
			}
			const FVector Side(FMath::FRandRange(-1.2f, 1.2f), 0, FMath::FRandRange(-0.6f, 0.6f));
			return { EPlanType::House, GuideHouse, nullptr, Houses[GuideHouse].Door + Side };
		}
		break;
	default:
		break;
	}
	// GoBell / RingBell (and the CALL, the warm-up): the bell, your own spot by it
	const int32 I = FMath::Max(0, Kids.IndexOfByKey(K));
	return { EPlanType::Idle, -1, nullptr, Tune::BELL_POS + FVector(I % 2 == 0 ? -0.8 : 0.8, 0, I < 2 ? 1.6 : -1.6) };
}
