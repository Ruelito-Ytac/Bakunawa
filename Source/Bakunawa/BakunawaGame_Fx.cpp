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
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"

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

UNiagaraComponent* ABakunawaGame::Fx(const TCHAR* Path, const FVector& PosG, float Scale, float Life)
{
	if (!FApp::CanEverRender())
	{
		return nullptr;   // headless sims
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
		return C;
	}
	return nullptr;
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
	// per wave slot: Waves::SOUND_FRONTS fronts and the ring at its drum; per hit: a flash, the shockwave ring, its
	// echo and Waves::SOUND_SPARKS sparks. (A swirl and a glint flew with the fronts too: the swirl never read, the
	// glint made the rings an eye, v4 grill.)
	constexpr int32 PARTS_PER_WAVE = Waves::SOUND_FRONTS + 1;
	constexpr int32 SOURCE = Waves::SOUND_FRONTS;
	constexpr int32 PARTS_PER_HIT = 3 + Waves::SOUND_SPARKS;
	constexpr float FRONT_GAPS = 3.0f;    // each front three arcs, not a closed ring (closed rings read as a bullseye)
	// radians a second the arcs turn, all one way, their gaps lined up (0.9 every other way whirled like blades,
	// v4.3 grill)
	constexpr float FRONT_TURN = 0.15f;
	// the flash: a warm core in an orange glare (white, it read as a second moon)
	const FLinearColor FLASH_CORE(1.0f, 0.85f, 0.55f), FLASH_RIM(1.0f, 0.45f, 0.08f);
	enum EPart : int32 { PartFront, PartSource, PartFlash, PartRing, PartSpark };
	/** What part I of the pool is. */
	EPart PartKind(int32 I)
	{
		const int32 HitBase = Tune::WAVE_FX_MAX * PARTS_PER_WAVE;
		if (I < HitBase)
		{
			const int32 J = I % PARTS_PER_WAVE;
			return J < SOURCE ? PartFront : PartSource;
		}
		const int32 J = (I - HitBase) % PARTS_PER_HIT;
		return J == 0 ? PartFlash : J <= 2 ? PartRing : PartSpark;
	}
	// gold, not fire-orange (the grill: orange arcs read as flames) nor pale (pale gold glow burned to white chalk,
	// v4 shots); a wave's tint leans its way
	const FLinearColor WAVE_GOLD(1.0f, 0.6f, 0.17f);
	const FLinearColor WHITE_HOT(1.0f, 0.97f, 0.88f);

	/** Where the camera is, how it is turned (the sprites face it) and how wide it sees (tan of half its view), or
	 *  Fallback looking down +X at 90 degrees when there is none. */
	struct FCamView
	{
		FVector Loc = FVector::ZeroVector, F = FVector::ForwardVector, R = FVector::RightVector, U = FVector::UpVector;
		float TanHalf = 1.0f, TanHalfV = 9.0f / 16.0f;
		/** How far in front of the camera P is (m, unreal P). */
		float Depth(const FVector& P) const { return float(FVector::DotProduct(P - Loc, F)) / 100.0f; }
		/** P's screen height, -1 bottom to 1 top (-1 when it is not in front). */
		float YNdc(const FVector& P) const
		{
			const float Z = Depth(P);
			return Z > 0.01f ? float(FVector::DotProduct(P - Loc, U)) / 100.0f / (Z * TanHalfV) : -1.0f;
		}
		/** How much of a part at P shows: none near the camera (from NearFrom to NearTo cm it fades in: a wave from a
		 *  drummer beside the camera would fill the screen) and, bUnderHud, none under the HUD at the top. */
		float Show(const FVector& P, float NearFrom, float NearTo, bool bUnderHud) const
		{
			return FMath::SmoothStep(NearFrom, NearTo, float(FVector::Dist(P, Loc))) * (bUnderHud ? Waves::TopFade(YNdc(P)) : 1.0f);
		}
	};
	FCamView CamView(const UWorld* W, const FVector& Fallback)
	{
		FCamView V;
		V.Loc = Fallback;
		const APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
		if (PC && PC->PlayerCameraManager)
		{
			V.Loc = PC->PlayerCameraManager->GetCameraLocation();
			const FRotationMatrix M(PC->PlayerCameraManager->GetCameraRotation());
			V.F = M.GetUnitAxis(EAxis::X);
			V.R = M.GetUnitAxis(EAxis::Y);
			V.U = M.GetUnitAxis(EAxis::Z);
			V.TanHalf = FMath::Tan(FMath::DegreesToRadians(0.5f * FMath::Clamp(PC->PlayerCameraManager->GetFOVAngle(), 10.0f, 170.0f)));
		}
		FVector2D Size(16.0, 9.0);
		if (GEngine && GEngine->GameViewport)
		{
			GEngine->GameViewport->GetViewportSize(Size);
		}
		V.TanHalfV = V.TanHalf * float(Size.Y / FMath::Max(Size.X, 1.0));
		return V;
	}

	/** Show part C at PosU turned Rot and scaled Scale3D, Alpha strong, Erode eaten and its band Width wide
	 *  (M_SoundBand); hidden at no alpha. */
	void PlacePart(UStaticMeshComponent* C, UMaterialInstanceDynamic* M, const FVector& PosU, const FQuat& Rot,
		const FVector& Scale3D, float Alpha, float Erode = 0.0f, float Width = 1.0f)
	{
		if (!C || !M)
		{
			return;
		}
		if (Alpha <= 0.002f || Scale3D.GetMin() <= 0.0f)
		{
			C->SetVisibility(false);
			return;
		}
		C->SetWorldLocationAndRotation(PosU, Rot);
		C->SetWorldScale3D(Scale3D);
		M->SetScalarParameterValue(TEXT("Alpha"), Alpha);
		M->SetScalarParameterValue(TEXT("Erode"), Erode);
		M->SetScalarParameterValue(TEXT("Width"), Width);
		C->SetVisibility(true);
	}
	/** A sprite (the engine plane, 1 m square, M_SoundGlint) Size m long and Thick m wide (square when 0) at PosU
	 *  facing the camera, its +X (a spark's head) along Spin from the camera's right. */
	void PlaceSprite(UStaticMeshComponent* C, UMaterialInstanceDynamic* M, const FCamView& V, const FVector& PosU,
		float Spin, float Size, float Alpha, float Thick = 0.0f)
	{
		const FVector Right = V.R * FMath::Cos(Spin) + V.U * FMath::Sin(Spin);
		PlacePart(C, M, PosU, FRotationMatrix::MakeFromXZ(Right, -V.F).ToQuat(),
			FVector(Size, Thick > 0.0f ? Thick : Size, 1.0f), Alpha);
	}
	/** A mesh round +X (Tools/fxart_sound.py) turned to Axis, rolled Roll radians about it. */
	FQuat AlongAxis(const FVector& Axis, float Roll)
	{
		return FRotationMatrix::MakeFromX(Axis).ToQuat() * FQuat(FVector::XAxisVector, Roll);
	}
}

void ABakunawaGame::LaunchWaveFx(const TCHAR* Path, const FVector& FromG, float Scale, const FLinearColor& Tint, bool bLoud)
{
	if (!FApp::CanEverRender())
	{
		return;   // headless sims
	}
	if (WaveParts.Num() == 0)
	{
		UMaterialInterface* Band = Shapes::Load(TEXT("/Game/Bakunawa/Materials/M_SoundBand.M_SoundBand"));
		// the hit's rings, flash and sparks draw over the head (behind its mesh the flash never showed, v4 grill)
		UMaterialInterface* BandTop = Shapes::Load(TEXT("/Game/Bakunawa/Materials/M_SoundBandTop.M_SoundBandTop"));
		UMaterialInterface* Glint = Shapes::Load(TEXT("/Game/Bakunawa/Materials/M_SoundGlint.M_SoundGlint"));
		UStaticMesh* Mesh[] = {
			LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Bakunawa/FX/SM_SoundFront.SM_SoundFront")),
			LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Bakunawa/FX/SM_SoundRing.SM_SoundRing")),
			LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane")) };
		bool bAll = Band && BandTop && Glint;
		for (UStaticMesh* S : Mesh)
		{
			bAll &= S != nullptr;
		}
		static bool bWarned = false;
		if (!bAll && !bWarned)
		{
			bWarned = true;
			UE_LOG(LogBakunawa, Warning, TEXT("M_SoundBand, M_SoundGlint or the wave meshes missing (Tools/run.ps1 -MakeAssets -Only soundfx): drum waves show their spells only"));
		}
		const int32 HitBase = Tune::WAVE_FX_MAX * PARTS_PER_WAVE;
		for (int32 I = 0; bAll && I < HitBase + WAVE_HITS * PARTS_PER_HIT; ++I)
		{
			const EPart Kind = PartKind(I);
			const bool bSprite = Kind == PartFlash || Kind == PartSpark;
			UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(bSprite ? Glint : Kind == PartRing ? BandTop : Band, this);
			UStaticMesh* S = Mesh[Kind == PartFront ? 0 : bSprite ? 2 : 1];
			// the noise flows round a front or a ring, each part its own; the fronts broken into arcs
			M->SetScalarParameterValue(TEXT("Seed"), float(I % 17) * 0.37f);
			M->SetScalarParameterValue(TEXT("Tiles"), Kind == PartFront ? 3.0f : 4.0f);
			M->SetScalarParameterValue(TEXT("Flow"), Kind == PartFront ? 0.35f : 0.5f);
			M->SetScalarParameterValue(TEXT("Gaps"), Kind == PartFront ? FRONT_GAPS : 0.0f);
			M->SetScalarParameterValue(TEXT("Shape"), Kind == PartSpark ? 1.0f : 0.0f);
			// the hot parts bright enough to bloom, and to show on the moon-lit sky when added to it
			// the hit brighter than the flight (the fronts at 1.6 outshone it, v4.3 grill)
			M->SetScalarParameterValue(TEXT("Glow"), Kind == PartFlash ? 4.0f : Kind == PartSpark ? 3.0f
				: Kind == PartRing ? 2.4f : Kind == PartFront ? 1.1f : 1.0f);
			M->SetVectorParameterValue(TEXT("Core"), Kind == PartFlash ? FLASH_CORE : WHITE_HOT);
			M->SetVectorParameterValue(TEXT("Edge"), Kind == PartFlash ? FLASH_RIM : WAVE_GOLD);
			UStaticMeshComponent* D = Shapes::AddMesh(this, nullptr, S, FVector::ZeroVector, FVector(1.0f),
				FRotator::ZeroRotator, M);
			D->SetCastShadow(false);
			// the flash over its sparks over its rings
			D->SetTranslucentSortPriority(Kind == PartSource ? 5 : Kind == PartFront || Kind == PartRing ? 6
				: Kind == PartFlash ? 8 : 7);
			D->SetVisibility(false);
			WaveParts.Add(D);
			WavePartMats.Add(M);
		}
		if (bAll)
		{
			WaveHitT.Init(-1.0, WAVE_HITS);   // no parts, no bursts
			WaveHitScale.Init(1.0f, WAVE_HITS);
			WaveHitLoud.Init(true, WAVE_HITS);
			WaveHitFrom.Init(FVector::ZeroVector, WAVE_HITS);
		}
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
	F.Slot = WaveParts.Num() > 0 && Slot < Tune::WAVE_FX_MAX ? Slot : INDEX_NONE;
	F.From = FromG + FVector(0, 1.2, 0);
	F.Launch = Clock;
	F.Path = Path;
	F.Scale = Scale;
	F.Tint = Tint;
	F.bLoud = bLoud;
	F.Col = FMath::Lerp(Tint.A > 0.0f ? Tint : WAVE_GOLD, WAVE_GOLD, 0.5f);   // a pot's: gold
	// the pack's spell only stands in when there are no parts: beside the fronts its notes read as stray letters
	F.bSpell = F.Slot != INDEX_NONE;
	for (int32 J = 0; F.Slot != INDEX_NONE && J < PARTS_PER_WAVE; ++J)
	{
		WavePartMats[F.Slot * PARTS_PER_WAVE + J]->SetVectorParameterValue(TEXT("Edge"), F.Col);
	}
	WaveFx.Add(F);
}

bool ABakunawaGame::LaunchWaveHit(float Scale, bool bLoud, const FVector& FromG)
{
	if (WaveHitT.Num() == 0)
	{
		return false;   // no parts (headless, or the materials are missing)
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
	WaveHitLoud[Best] = bLoud;
	WaveHitFrom[Best] = FromG;
	return true;
}

void ABakunawaGame::EndWaveFx(int32 I)
{
	FWaveFx& F = WaveFx[I];
	if (F.C.IsValid())
	{
		F.C->Deactivate();   // its sparkles fade where they are
	}
	for (int32 J = 0; F.Slot != INDEX_NONE && J < PARTS_PER_WAVE; ++J)
	{
		if (WaveParts.IsValidIndex(F.Slot * PARTS_PER_WAVE + J))
		{
			WaveParts[F.Slot * PARTS_PER_WAVE + J]->SetVisibility(false);
		}
	}
	WaveFx.RemoveAt(I);
}

void ABakunawaGame::TickWaveFx()
{
	const FVector To = Serpent ? Serpent->HeadG() : FVector(0, 0, -42);
	const FCamView V = CamView(GetWorld(), G2U(To));
	for (int32 I = WaveFx.Num() - 1; I >= 0; --I)
	{
		FWaveFx& F = WaveFx[I];
		const float U = float((Clock - F.Launch) / Tune::WAVE_FLIGHT);
		if (U >= 1.0f)
		{
			EndWaveFx(I);
			continue;
		}
		// slow off the drum, where the path crosses most of the screen (Waves::PathAt)
		const FVector P = G2U(Waves::ArcPoint(F.From, To, Waves::PathAt(U)));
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
		// the fronts fly along the path at P, nested on one centre behind it, so they read as rings flying away
		// and as ")))" from the side; they grow when far off so the wave never shrinks to a speck
		const int32 Base = F.Slot * PARTS_PER_WAVE;
		auto PathDir = [&](float At)
		{
			const FVector D = G2U(Waves::ArcPoint(F.From, To, FMath::Min(1.0f, At + 0.02f)))
				- G2U(Waves::ArcPoint(F.From, To, FMath::Max(0.0f, At - 0.02f)));
			return D.IsNearlyZero() ? FVector::UpVector : D.GetSafeNormal();
		};
		const FVector Tan = PathDir(Waves::PathAt(U));
		const Waves::FFxLook Lead = Waves::Front(U, 0, F.Scale);
		const float Grow = Waves::ScreenGrow(2.0f * Lead.Size * Waves::SOUND_FRONT_RIM, F.Scale,
			Waves::FrontFloor(U, F.bLoud), V.Depth(P), V.TanHalf);
		// from 2 m out, fully from 5 m: you see it leave (it showed only from 12 m, popping in near the head)
		const float Show = V.Show(P, 200.0f, 500.0f, true);
		const FVector Centre = P - Tan * (Lead.Size * Grow * Waves::SOUND_FRONT_DEPTH * 100.0f);
		// a loud wave (yours, the chorus) draws every front and its drum's ring; a friend's or a villager's one quiet
		// front (Waves::Fronts)
		const int32 Fronts = Waves::Fronts(F.bLoud);
		// head-on the innermost goes (Waves::HeadOnInner): nested rings there read as a target on the face
		const float CosAxis = float(FMath::Abs(FVector::DotProduct(Tan, (P - V.Loc).GetSafeNormal())));
		const float Quiet = F.bLoud ? 1.0f : Waves::SOUND_QUIET_ALPHA;
		const float Loud = F.bLoud ? 1.0f : 0.0f;
		for (int32 K = 0; K < Waves::SOUND_FRONTS; ++K)
		{
			const Waves::FFxLook L = Waves::Front(U, K, F.Scale);
			// its arcs turning slowly, each front its own way round
			const float Roll = FRONT_TURN * float(Clock - F.Launch) + 1.1f * float(F.Slot) + 2.3f * float(K);
			const float Inner = K == Waves::SOUND_FRONTS - 1 ? Waves::HeadOnInner(CosAxis) : 1.0f;
			PlacePart(WaveParts[Base + K], WavePartMats[Base + K], Centre, AlongAxis(Tan, Roll),
				FVector(L.Size * Grow), L.Alpha * Show * Inner * (K < Fronts ? Quiet : 0.0f), L.Erode, L.Width);
		}
		// the ring at its drum as it leaves, facing the way the wave goes, 2 m up (at 1.2 m it hid under the rhythm
		// lane): small, so it shows close to the camera too (from 1.5 m), and never big (a bell's filled a third of
		// the screen)
		const FVector SrcU = G2U(F.From + FVector(0.0, 0.8, 0.0));
		const Waves::FFxLook Src = Waves::Source(U, F.Scale);
		const float SrcGrow = Waves::ScreenGrow(Waves::Source(0.5f * Waves::SOUND_SOURCE_U, F.Scale).Size, F.Scale,
			0.6f * Waves::SOUND_ARC_MIN_SCREEN, V.Depth(SrcU), V.TanHalf);
		const float SrcSize = Src.Size * SrcGrow * Waves::ScreenShrink(Waves::Source(Waves::SOUND_SOURCE_U, F.Scale).Size
			* SrcGrow, Waves::SOUND_SOURCE_MAX_SCREEN, V.Depth(SrcU), V.TanHalf);
		PlacePart(WaveParts[Base + SOURCE], WavePartMats[Base + SOURCE], SrcU, AlongAxis(PathDir(0.0f), 0.0f),
			FVector(0.5f * SrcSize), Src.Alpha * V.Show(SrcU, 150.0f, 400.0f, true) * Loud, Src.Erode, Src.Width);   // the ring: 1 m round
	}
	// the hits on the head's crown (2 m over the snout: off the eyes and the mouth, which warn of its attacks), a
	// little toward the camera so the head's own mesh does not cut through them. They show under the HUD too: with
	// the head high on the screen, the hit is the payoff, and it is short
	const int32 HitBase = Tune::WAVE_FX_MAX * PARTS_PER_WAVE;
	const FVector HeadU = G2U(To) + FVector(0.0f, 0.0f, 200.0f);
	const FVector HitU = HeadU + (V.Loc - HeadU).GetSafeNormal() * 300.0f;
	const FVector Facing = (V.Loc - HitU).GetSafeNormal();
	const float HitShow = V.Show(HitU, 500.0f, 1200.0f, false);
	for (int32 I = 0; I < WaveHitT.Num(); ++I)
	{
		if (WaveHitT[I] < 0.0)
		{
			continue;
		}
		const float Age = float(Clock - WaveHitT[I]);
		if (Age >= Waves::SOUND_IMPACT_SECS)
		{
			WaveHitT[I] = -1.0;   // its alpha is 0 now: hidden below
		}
		const int32 D = HitBase + I * PARTS_PER_HIT;
		const float Sc = WaveHitScale[I];
		// a floor so a far hit reads, and a cap so the head swinging close to the camera does not fill the screen
		float Grow = Waves::ScreenGrow(Waves::Flash(0.0f, Sc).Size, Sc, Waves::SOUND_HIT_MIN_SCREEN, V.Depth(HitU),
			V.TanHalf);
		Grow *= Waves::ScreenShrink(Waves::Ring(0.2f, 0, Sc).Size * Grow, Waves::SOUND_HIT_MAX_SCREEN, V.Depth(HitU),
			V.TanHalf);
		// a friend's or a villager's: only a small flash (every quiet hit flashing full size strobed, v4.2 grill)
		const float Loud = WaveHitLoud[I] ? 1.0f : 0.0f;
		const Waves::FFxLook Fl = Waves::Flash(Age, Sc);
		// splatted across the wave's flight on the screen, each hit turned a little its own way (up to 20 degrees);
		// round when the flight comes at the camera (Waves::FlashWidth)
		const FVector Flight = HitU - G2U(WaveHitFrom[I]);
		const float OnX = float(FVector::DotProduct(Flight, V.R)), OnY = float(FVector::DotProduct(Flight, V.U));
		const float OnScreen = FMath::Sqrt(OnX * OnX + OnY * OnY) / FMath::Max(float(Flight.Size()), 1.0f);
		const float Across = FMath::Atan2(OnY, OnX) + 0.5f * PI + 0.35f * FMath::Sin(7.3f * float(I) + 3.1f * float(Sc));
		const float FlashLen = Fl.Size * Grow * (WaveHitLoud[I] ? 1.0f : Waves::SOUND_QUIET_HIT);
		PlaceSprite(WaveParts[D], WavePartMats[D], V, HitU, Across, FlashLen, Fl.Alpha * HitShow,
			FlashLen * Waves::FlashWidth(OnScreen));
		WavePartMats[D]->SetScalarParameterValue(TEXT("Rays"), Fl.Rays);
		for (int32 K = 0; K < 2; ++K)
		{
			const Waves::FFxLook R = Waves::Ring(Age, K, Sc);
			PlacePart(WaveParts[D + 1 + K], WavePartMats[D + 1 + K], HitU, AlongAxis(Facing, 0.7f * float(K + I)),
				FVector(0.5f * R.Size * Grow), R.Alpha * HitShow * Loud, R.Erode, R.Width);   // the ring: 1 m round
		}
		for (int32 K = 0; K < Waves::SOUND_SPARKS; ++K)
		{
			const Waves::FFxLook S = Waves::Spark(Age, K, Sc);
			const float Spin = S.Spin + 0.9f * float(I);   // each hit its own burst
			const FVector Out = V.R * FMath::Cos(Spin) + V.U * FMath::Sin(Spin);
			// thin at any length (scaled square, the long ones came out fat: petals), but not hair (0.4 m: 1-2 px dashes)
			PlaceSprite(WaveParts[D + 3 + K], WavePartMats[D + 3 + K], V, HitU + Out * (S.Back * Grow * 100.0f), Spin,
				S.Size * Grow, S.Alpha * HitShow * Loud, 0.8f * Sc * Grow);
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
