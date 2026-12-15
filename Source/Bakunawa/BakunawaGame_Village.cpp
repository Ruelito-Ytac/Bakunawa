// The living village at night (docs/superpowers/specs/2026-12-15-night-village-design.md): injuries from tail slams,
// healing on the beat, people getting up by themselves. The rules live in Village.h; this wires them to the match.
#include "BakunawaGame.h"
#include "BakunawaHUD.h"
#include "Kid.h"
#include "Look.h"
#include "Tune.h"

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
	Fx(Look::FxLevelUp, V.Pos, Healer ? 0.5f : 0.3f);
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
	Fx(Look::FxLevelUp, K->GPos(), Healer ? 0.5f : 0.3f);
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
		Fx(Look::FxLevelUp, At, 0.25f, 0.6f);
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
