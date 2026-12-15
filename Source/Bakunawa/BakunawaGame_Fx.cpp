// Spell effects from the Free Spells Niagara pack (Look.h): tail-slam shockwave, a burst when a house wakes and on every
// kid when THE CALL works. (Music notes on SABAY beats were tried: SABAY happens nearly every beat, they buried the reads.)
#include "BakunawaGame.h"
#include "Look.h"
#include "Tune.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "NiagaraUserRedirectionParameterStore.h"
#include "Kid.h"
#include "Serpent.h"
#include "Shapes.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	/** Recolour a pack system: each of its colour user parameters keeps its brightness and takes Tint's hue. Its
	 *  "Ray" sprites (Aura_Lightning's rising chevrons: a level-up, not an attack) are switched off. */
	void TintFx(UNiagaraComponent* C, UNiagaraSystem* S, const FLinearColor& Tint)
	{
		for (const FNiagaraVariable& V : S->GetExposedParameters().ReadParameterVariables())
		{
			if (V.GetName().ToString().EndsWith(TEXT("Scale_Ray")))
			{
				if (V.GetType() == FNiagaraTypeDefinition::GetFloatDef())
				{
					C->SetVariableFloat(V.GetName(), 0.0f);
				}
				else if (V.GetType() == FNiagaraTypeDefinition::GetVec3Def())
				{
					C->SetVariableVec3(V.GetName(), FVector::ZeroVector);
				}
				static bool bSaid = false;
				if (!bSaid)
				{
					bSaid = true;
					UE_LOG(LogBakunawa, Display, TEXT("FX %s: %s off (%s)"), *S->GetName(), *V.GetName().ToString(), *V.GetType().GetName());
				}
			}
			if (V.GetType() == FNiagaraTypeDefinition::GetColorDef())
			{
				const FLinearColor D = S->GetExposedParameters().GetParameterValue<FLinearColor>(V);
				const float Bright = D.GetMax() > 0.0f ? D.GetMax() : 4.0f;
				C->SetVariableLinearColor(V.GetName(), FLinearColor(Tint.R * Bright, Tint.G * Bright, Tint.B * Bright, D.A));
			}
		}
	}
}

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
	// loading a system on its first use stalls a frame: load them with the village
	for (const TCHAR* P : { Look::FxShockwave, Look::FxLevelUp, Look::FxNotes, Look::FxBellWave, Look::FxImpact,
		Look::FxHealAura, Look::FxHealBuff })
	{
		Look::Get<UNiagaraSystem>(P);
	}
	if (bFxGallery)
	{
		// which candidates can be tinted: their user parameters
		for (const TCHAR* P : Look::FxCandidates)
		{
			if (UNiagaraSystem* S = Look::Get<UNiagaraSystem>(P))
			{
				TArray<FNiagaraVariable> Params;
				S->GetExposedParameters().GetUserParameters(Params);
				FString Names;
				for (const FNiagaraVariable& V : S->GetExposedParameters().ReadParameterVariables())
				{
					Names += V.GetName().ToString();
					if (V.GetType() == FNiagaraTypeDefinition::GetColorDef())
					{
						Names += S->GetExposedParameters().GetParameterValue<FLinearColor>(V).ToString();
					}
					Names += TEXT(" ");
				}
				UE_LOG(LogBakunawa, Display, TEXT("FX %s user params: %s"), *S->GetName(), *Names);
			}
		}
	}
}

void ABakunawaGame::LaunchWaveFx(const TCHAR* Path, const FVector& FromG, float Scale, const FLinearColor& Tint)
{
	if (!FApp::CanEverRender())
	{
		return;   // headless sims
	}
	if (Orbs.Num() == 0)
	{
		for (int32 I = 0; I < Tune::WAVE_FX_MAX; ++I)
		{
			UMaterialInstanceDynamic* M = Shapes::Unlit(this, FLinearColor::White, 2.6f);   // bright, still coloured
			UStaticMeshComponent* O = Shapes::Ball(this, nullptr, 0.5f, FVector::ZeroVector, M);
			O->SetCastShadow(false);
			O->SetVisibility(false);
			Orbs.Add(O);
			OrbMats.Add(M);
			OrbR.Add(0.5f);
		}
	}
	while (WaveFx.Num() >= Tune::WAVE_FX_MAX)
	{
		EndWaveFx(0);
	}
	// a free orb (one always is: at most WAVE_FX_MAX - 1 waves fly now)
	int32 Orb = 0;
	while (Orb < Orbs.Num() && WaveFx.ContainsByPredicate([Orb](const FWaveFx& F) { return F.Orb == Orb; }))
	{
		++Orb;
	}
	const FVector From = FromG + FVector(0, 1.2, 0);
	const FLinearColor Col = Tint.A > 0.0f ? Tint : FLinearColor(1.0f, 0.86f, 0.55f);   // a pot's: warm cream
	if (Orbs.IsValidIndex(Orb))
	{
		OrbMats[Orb]->SetVectorParameterValue(TEXT("Color"), Col);
		OrbR[Orb] = 0.28f * Scale;
		Orbs[Orb]->SetWorldLocation(G2U(From));
		Orbs[Orb]->SetRelativeScale3D(FVector(2.0f * OrbR[Orb]));
		Orbs[Orb]->SetVisibility(true);
	}
	FWaveFx F;
	F.Orb = Orbs.IsValidIndex(Orb) ? Orb : INDEX_NONE;
	F.From = From;
	F.Launch = Clock;
	F.Path = Path;
	F.Scale = Scale;
	F.Tint = Tint;
	WaveFx.Add(F);
}

void ABakunawaGame::EndWaveFx(int32 I)
{
	FWaveFx& F = WaveFx[I];
	if (F.C.IsValid())
	{
		F.C->Deactivate();   // its sparkles fade where they are
	}
	if (Orbs.IsValidIndex(F.Orb))
	{
		Orbs[F.Orb]->SetVisibility(false);
	}
	WaveFx.RemoveAt(I);
}

void ABakunawaGame::TickWaveFx()
{
	const FVector To = Serpent ? Serpent->HeadG() : FVector(0, 0, -42);
	for (int32 I = WaveFx.Num() - 1; I >= 0; --I)
	{
		FWaveFx& F = WaveFx[I];
		const float U = float((Clock - F.Launch) / Tune::WAVE_FLIGHT);
		if (U >= 1.0f)
		{
			EndWaveFx(I);
			continue;
		}
		const FVector P = G2U(Waves::ArcPoint(F.From, To, U));
		if (!F.bSpell && U >= 0.2f)
		{
			F.bSpell = true;
			if (UNiagaraSystem* S = Look::Get<UNiagaraSystem>(F.Path))
			{
				UNiagaraComponent* C = UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, S, P, FRotator::ZeroRotator,
					FVector(F.Scale), true, true, ENCPoolMethod::None);
				if (C && F.Tint.A > 0.0f)
				{
					TintFx(C, S, F.Tint);
				}
				F.C = C;
			}
		}
		if (F.C.IsValid())
		{
			F.C->SetWorldLocation(P);
		}
		if (Orbs.IsValidIndex(F.Orb))
		{
			Orbs[F.Orb]->SetWorldLocation(P);
			// it swells a little on the way, so it still reads near the head, 40 m out
			Orbs[F.Orb]->SetRelativeScale3D(FVector(2.0f * OrbR[F.Orb] * (1.0f + 0.8f * U)));
		}
	}
}

void ABakunawaGame::FxGallery()
{
	if (!bFxGallery || Clock < FxGalleryT)
	{
		return;
	}
	FxGalleryT = Clock + 2.5;
	// the drum-wave candidates in a row 3 m seaward of the player (left to right = Look::FxCandidates order), and
	// one of them in turn flying to the Bakunawa's head
	const FVector P = Player ? Player->GPos() : FVector(0, 0, 6);
	const int32 N = UE_ARRAY_COUNT(Look::FxCandidates);
	for (int32 I = 0; I < N; ++I)
	{
		Fx(Look::FxCandidates[I], P + FVector((I - (N - 1) * 0.5) * 1.6, 0.6, -3.0), 0.8f, 2.4f);
	}
	LaunchWaveFx(Look::FxCandidates[FxGalleryI % N], P, 1.4f);
	UE_LOG(LogBakunawa, Display, TEXT("FX gallery: flying %d at %.1f"), FxGalleryI % N, Clock);
	++FxGalleryI;
}
