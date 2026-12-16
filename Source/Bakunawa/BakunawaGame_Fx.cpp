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
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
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

namespace
{
	constexpr int32 DISCS_PER_WAVE = 1 + Waves::SOUND_RINGS;

	/** Where the camera is (the discs that face it), or Fallback when there is none. */
	FVector CameraU(const UWorld* W, const FVector& Fallback)
	{
		const APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
		return PC && PC->PlayerCameraManager ? PC->PlayerCameraManager->GetCameraLocation() : Fallback;
	}
}

void ABakunawaGame::LaunchWaveFx(const TCHAR* Path, const FVector& FromG, float Scale, const FLinearColor& Tint)
{
	if (!FApp::CanEverRender())
	{
		return;   // headless sims
	}
	if (WaveDiscs.Num() == 0)
	{
		UMaterialInterface* Master = Shapes::Load(TEXT("/Game/Bakunawa/Materials/M_SoundRing.M_SoundRing"));
		if (!Master)
		{
			UE_LOG(LogBakunawa, Warning, TEXT("M_SoundRing missing (Tools/run.ps1 -MakeAssets -Only soundring): drum waves show their spells only"));
		}
		for (int32 I = 0; Master && I < Tune::WAVE_FX_MAX * DISCS_PER_WAVE + WAVE_HITS; ++I)
		{
			UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(Master, this);
			UStaticMeshComponent* D = Shapes::Disc(this, nullptr, 1.0f, FVector::ZeroVector, M);
			D->SetTranslucentSortPriority(6);
			D->SetVisibility(false);
			WaveDiscs.Add(D);
			WaveDiscMats.Add(M);
		}
		WaveHitT.Init(-1.0, WAVE_HITS);
		WaveHitScale.Init(1.0f, WAVE_HITS);
	}
	while (WaveFx.Num() >= Tune::WAVE_FX_MAX)
	{
		EndWaveFx(0);
	}
	// a free slot (one always is: at most WAVE_FX_MAX - 1 waves fly now)
	int32 Slot = 0;
	while (Slot < Tune::WAVE_FX_MAX && WaveFx.ContainsByPredicate([Slot](const FWaveFx& F) { return F.Slot == Slot; }))
	{
		++Slot;
	}
	FWaveFx F;
	F.Slot = WaveDiscs.Num() > 0 && Slot < Tune::WAVE_FX_MAX ? Slot : INDEX_NONE;
	F.From = FromG + FVector(0, 1.2, 0);
	F.Launch = Clock;
	F.Path = Path;
	F.Scale = Scale;
	F.Tint = Tint;
	F.Col = Tint.A > 0.0f ? Tint : FLinearColor(1.0f, 0.74f, 0.34f);   // a pot's: warm gold (cream washed out on the sky)
	WaveFx.Add(F);
}

void ABakunawaGame::LaunchWaveHit(float Scale)
{
	if (WaveHitT.Num() == 0)
	{
		return;   // no discs (headless, or the material is missing)
	}
	// a free burst, else the oldest
	int32 Best = 0;
	for (int32 I = 0; I < WaveHitT.Num(); ++I)
	{
		if (WaveHitT[I] < 0.0)
		{
			Best = I;
			break;
		}
		if (WaveHitT[I] < WaveHitT[Best])
		{
			Best = I;
		}
	}
	WaveHitT[Best] = Clock;
	WaveHitScale[Best] = Scale;
}

void ABakunawaGame::PlaceSoundDisc(int32 D, const FVector& PosU, const FVector& AxisU, const Waves::FRingLook& L,
	const FLinearColor& Col, float Ring, float Fill, float Core, float Glow)
{
	if (!WaveDiscs.IsValidIndex(D))
	{
		return;
	}
	UStaticMeshComponent* C = WaveDiscs[D];
	if (L.Alpha <= 0.002f || L.Radius <= 0.0f)
	{
		C->SetVisibility(false);
		return;
	}
	// a wave from a drummer beside the camera would fill the screen: it shows only from 5 m out, fully from 12 m
	const float Near = FMath::SmoothStep(500.0f, 1200.0f, float(FVector::Dist(PosU, CameraU(GetWorld(), PosU + FVector(0, 0, 1e5)))));
	if (L.Alpha * Near <= 0.002f)
	{
		C->SetVisibility(false);
		return;
	}
	const float Cover = L.Radius + L.Width + 0.1f;   // m: the disc a little wider than its ring
	C->SetWorldLocation(PosU);
	C->SetWorldRotation(FRotationMatrix::MakeFromZ(AxisU.GetSafeNormal()).Rotator());
	C->SetWorldScale3D(FVector(2.0f * Cover, 2.0f * Cover, 0.02f));
	UMaterialInstanceDynamic* M = WaveDiscMats[D];
	M->SetVectorParameterValue(TEXT("Color"), Col);
	M->SetScalarParameterValue(TEXT("Glow"), Glow);
	M->SetScalarParameterValue(TEXT("Alpha"), L.Alpha * Near);
	M->SetScalarParameterValue(TEXT("Radius"), L.Radius * 100.0f);
	M->SetScalarParameterValue(TEXT("Width"), L.Width * 100.0f);
	M->SetScalarParameterValue(TEXT("Soft"), L.Width * 50.0f);
	M->SetScalarParameterValue(TEXT("Ring"), Ring);
	M->SetScalarParameterValue(TEXT("Fill"), Fill);
	M->SetScalarParameterValue(TEXT("Core"), Core);
	C->SetVisibility(true);
}

void ABakunawaGame::EndWaveFx(int32 I)
{
	FWaveFx& F = WaveFx[I];
	if (F.C.IsValid())
	{
		F.C->Deactivate();   // its sparkles fade where they are
	}
	for (int32 J = 0; F.Slot != INDEX_NONE && J < DISCS_PER_WAVE; ++J)
	{
		if (WaveDiscs.IsValidIndex(F.Slot * DISCS_PER_WAVE + J))
		{
			WaveDiscs[F.Slot * DISCS_PER_WAVE + J]->SetVisibility(false);
		}
	}
	WaveFx.RemoveAt(I);
}

void ABakunawaGame::TickWaveFx()
{
	const FVector To = Serpent ? Serpent->HeadG() : FVector(0, 0, -42);
	const FVector CamU = CameraU(GetWorld(), G2U(To) + FVector(0, 0, 0));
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
		if (F.Slot == INDEX_NONE)
		{
			continue;
		}
		const int32 Base = F.Slot * DISCS_PER_WAVE;
		// the core: a soft glow facing the camera
		PlaceSoundDisc(Base, P, CamU - P, Waves::Core(U, F.Scale), F.Col, 0.0f, 0.0f, 0.7f, 1.2f);   // a faint glow: the rings carry the wave (a full core read as a disc again)
		// the rings: each where the wave was a moment ago, facing along the path but turned a little to the camera (seen
		// from the side a ring is an ellipse, not a line)
		for (int32 K = 0; K < Waves::SOUND_RINGS; ++K)
		{
			const Waves::FRingLook L = Waves::Ring(U, K, F.Scale);
			const FVector Pk = G2U(Waves::ArcPoint(F.From, To, L.U));
			const FVector Tan = (G2U(Waves::ArcPoint(F.From, To, FMath::Min(1.0f, L.U + 0.02f)))
				- G2U(Waves::ArcPoint(F.From, To, FMath::Max(0.0f, L.U - 0.02f)))).GetSafeNormal();
			// a ring looks the same from both sides: take the path direction that faces the camera, or a wave flying away
			// from the camera cancels the turn and its rings lie flat, edge-on (2026-12-16 shots)
			const FVector ToCam = (CamU - Pk).GetSafeNormal();
			const FVector Axis = (FVector::DotProduct(Tan, ToCam) < 0.0f ? -Tan : Tan) + 0.7f * ToCam;
			PlaceSoundDisc(Base + 1 + K, Pk, Axis, L, F.Col, 1.0f, 0.18f, 0.0f, 1.0f);
		}
	}
	// the bursts on the head
	const int32 HitBase = Tune::WAVE_FX_MAX * DISCS_PER_WAVE;
	const FVector HeadU = G2U(To);
	for (int32 I = 0; I < WaveHitT.Num(); ++I)
	{
		if (WaveHitT[I] < 0.0)
		{
			continue;
		}
		const float Age = float(Clock - WaveHitT[I]);
		const Waves::FRingLook L = Waves::Impact(Age, WaveHitScale[I]);
		if (Age >= Waves::SOUND_IMPACT_SECS)
		{
			WaveHitT[I] = -1.0;
		}
		PlaceSoundDisc(HitBase + I, HeadU, CamU - HeadU, L, FLinearColor(1.0f, 0.68f, 0.26f), 1.0f, 0.25f, 0.0f, 1.3f);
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
