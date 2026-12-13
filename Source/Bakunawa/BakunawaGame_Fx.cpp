// Spell effects from the Free Spells Niagara pack (Look.h): tail-slam shockwave, notes on SABAY beats, a burst when
// a house wakes and on every kid when THE CALL works.
#include "BakunawaGame.h"
#include "Look.h"
#include "Tune.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"

void ABakunawaGame::Fx(const TCHAR* Path, const FVector& PosG, float Scale)
{
	if (!FApp::CanEverRender())
	{
		return;   // headless sims
	}
	if (UNiagaraSystem* S = Look::Get<UNiagaraSystem>(Path))
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, S, G2U(PosG), FRotator::ZeroRotator, FVector(Scale), true, true,
			ENCPoolMethod::AutoRelease);
	}
}

void ABakunawaGame::PreloadFx()
{
	// loading a system on its first SABAY stalls a frame: load them with the village
	for (const TCHAR* P : { Look::FxShockwave, Look::FxNotes, Look::FxLevelUp })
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
	Fx(Look::FxNotes, FVector(0, 1.2, 9.5));
	Fx(Look::FxLevelUp, FVector(6, 0, 9.5));
}
