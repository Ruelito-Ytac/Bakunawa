// Spell effects from the Free Spells Niagara pack (Look.h): tail-slam shockwave, a burst when a house wakes and on every
// kid when THE CALL works. (Music notes on SABAY beats were tried: SABAY happens nearly every beat, they buried the reads.)
#include "BakunawaGame.h"
#include "Look.h"
#include "Tune.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"

void ABakunawaGame::Fx(const TCHAR* Path, const FVector& PosG, float Scale, float Life)
{
	if (!FApp::CanEverRender())
	{
		return;   // headless sims
	}
	if (UNiagaraSystem* S = Look::Get<UNiagaraSystem>(Path))
	{
		// not pooled: the stop below must never hit a component that was handed to another effect
		UNiagaraComponent* C = UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, S, G2U(PosG), FRotator::ZeroRotator,
			FVector(Scale), true, true, ENCPoolMethod::None);
		if (C)
		{
			FxLive.Add({ C, GetWorld()->GetTimeSeconds() + Life });
		}
	}
}

void ABakunawaGame::TickFx()
{
	// stop every effect after its life (some pack systems loop); its particles fade out
	const double Now = GetWorld()->GetTimeSeconds();
	for (int32 I = FxLive.Num() - 1; I >= 0; --I)
	{
		if (!FxLive[I].Key.IsValid())
		{
			FxLive.RemoveAtSwap(I);
		}
		else if (Now >= FxLive[I].Value)
		{
			FxLive[I].Key->Deactivate();
			FxLive.RemoveAtSwap(I);
		}
	}
}

void ABakunawaGame::PreloadFx()
{
	// loading a system on its first SABAY stalls a frame: load them with the village
	for (const TCHAR* P : { Look::FxShockwave, Look::FxLevelUp })
	{
		Look::Get<UNiagaraSystem>(P);
	}
}

void ABakunawaGame::FxGallery()
{
	if (!bFxGallery || Clock < FxGalleryT)
	{
		return;
	}
	FxGalleryT = Clock + 2.0;
	Fx(Look::FxShockwave, FVector(-6, 0.05, 10.5), Tune::SLAM_R / 2.0f);
	Fx(Look::FxLevelUp, FVector(6, 0, 9.5));
}
