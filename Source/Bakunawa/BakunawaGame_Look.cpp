// The eclipse look: everything that follows the MOON bar (moon, moonlight, sky, fog, sea), the colour grade, plus the
// small per-frame motion (torch flicker, drum pulse, bell swing). Silver-blue -> violet -> blood red;
// warm light means awake (torches, lit windows, the drum lamp).
#include "BakunawaGame.h"
#include "BakunawaHUD.h"
#include "Serpent.h"
#include "Shapes.h"
#include "Tune.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NiagaraComponent.h"
#include "Look.h"

namespace Look
{
	// light levels (calibrated against screenshots; manual exposure). The sun / moon, sky, fog and sea come from
	// DayLook::Preset (DayLook.cpp); these are the warm lights, scaled by the preset's NightK.
	constexpr float TORCH_CD = 22.0f;          // at the spike's energy 1.5; small warm pools, the sleeping village stays moonlit
	constexpr float WINDOW_CD = 10.0f;
	constexpr float DRUM_CD = 6.0f;
	constexpr float DRUM_BEAT_CD = 26.0f;
}

void ABakunawaGame::UpdateLook(float Dt)
{
	const float E = FMath::Clamp(Eaten, 0.0f, 1.0f);
	DayLook::FLightSet L = DayLook::Preset(TimeOfDay, E);
	if (Mode == EPlayMode::Day && SunsetShown > 0.001f)
	{
		L = DayLook::Blend(L, DayLook::Preset(DayLook::ETime::Night, 0.0f), SunsetShown);   // the sunset's lamps
	}
	const FLinearColor MoonCol = FMath::Lerp(FLinearColor(1.0f, 0.96f, 0.82f), FLinearColor(0.8f, 0.16f, 0.08f), E);
	MoonMat->SetScalarParameterValue(TEXT("Bite"), E);
	MoonMat->SetVectorParameterValue(TEXT("Col"), MoonCol);
	Moon->SetVisibility(L.Moon > 0.01f);

	// the sun by day, the moon at night: one directional light
	MoonLight->SetWorldRotation(G2U(L.LightDirG).Rotation());
	MoonLight->SetLightColor(L.LightColor);
	MoonLight->SetIntensity(L.LightLux);
	if (!FMath::IsNearlyEqual(MoonLight->BloomScale, L.Shafts))
	{
		MoonLight->BloomScale = L.Shafts;
		MoonLight->MarkRenderStateDirty();
	}

	const FVector ToLightU = G2U(-L.LightDirG).GetSafeNormal();
	SkyMat->SetVectorParameterValue(TEXT("Top"), L.SkyTop);
	SkyMat->SetVectorParameterValue(TEXT("Horizon"), L.SkyHorizon);
	SkyMat->SetVectorParameterValue(TEXT("Below"), L.SkyBelow);
	SkyMat->SetVectorParameterValue(TEXT("Glow"), L.SkyGlow);
	SkyMat->SetVectorParameterValue(TEXT("GlowDir"), FLinearColor(ToLightU));
	SkyMat->SetScalarParameterValue(TEXT("GlowSize"), L.GlowSize);
	SkyMat->SetVectorParameterValue(TEXT("Band"), L.Band);
	SkyMat->SetVectorParameterValue(TEXT("SunDir"), FLinearColor(ToLightU));
	SkyMat->SetVectorParameterValue(TEXT("SunCol"), L.LightColor * (4.0f * (1.0f - L.NightK)));
	SkyMat->SetScalarParameterValue(TEXT("Clouds"), L.Clouds);
	SkyMat->SetVectorParameterValue(TEXT("CloudCol"), L.CloudColor);
	Stars->SetVisibility(L.Stars > 0.01f);
	StarMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.85f, 0.88f, 1.0f) * L.Stars);
	SkyLight->SetIntensity(L.SkyLight);

	Fog->SetFogDensity(L.FogDensity);
	Fog->SetFogHeightFalloff(L.FogFalloff);
	Fog->SecondFogData.FogDensity = L.Mist;
	Fog->SecondFogData.FogHeightFalloff = 2.0f;           // mist: thick at the water, gone a few metres up
	Fog->SecondFogData.FogHeightOffset = 100.0f;           // relative to the fog component (z -200): the sea surface
	Fog->SetFogInscatteringColor(L.FogColor);
	Fog->SetVolumetricFogAlbedo(L.FogAlbedo.ToFColor(true));
	Fog->SetVolumetricFogExtinctionScale(L.FogExtinction);

	SeaMat->SetVectorParameterValue(TEXT("Deep"), L.SeaDeep);
	SeaMat->SetVectorParameterValue(TEXT("Tint"), L.SeaTint);
	// clear water (Single Layer Water): by day light scatters in it (teal shallows); at night the moon would light the
	// water volume into a cyan glow under the glitter path, so the water scatters far less and stays deep blue
	SeaMat->SetScalarParameterValue(TEXT("ScatterK"), FMath::Lerp(0.0025f, 0.0004f, L.NightK));

	FPostProcessSettings& S = Post->Settings;
	S.bOverride_SceneColorTint = true;
	S.SceneColorTint = L.SceneTint;
	S.AutoExposureBias = L.Exposure;
	// the clean grade (look pass 4: no painterly filter): a little richer than life, gentle contrast, warm or cool
	S.bOverride_ColorSaturation = true;
	S.ColorSaturation = FVector4(1.0, 1.0, 1.0, L.Saturation);
	S.bOverride_ColorContrast = true;
	S.ColorContrast = FVector4(1.0, 1.0, 1.0, L.Contrast);
	S.bOverride_ColorGain = true;
	S.ColorGain = FVector4(L.Gain.R, L.Gain.G, L.Gain.B, 1.0);
	// the shade, lifted by day and a touch cooler, a little less saturated (DayLook: ShadowLift, ShadowSat)
	const float Cool = FMath::Clamp(L.ShadowLift - 1.0f, 0.0f, 1.0f);
	S.bOverride_ColorGainShadows = true;
	S.ColorGainShadows = FVector4(1.0 - 0.06 * Cool, 1.0, 1.0 + 0.1 * Cool, L.ShadowLift);
	S.bOverride_ColorSaturationShadows = true;
	S.ColorSaturationShadows = FVector4(1.0, 1.0, 1.0, L.ShadowSat);
	// the unlit ground rings follow the light (manual exposure: day is 3-5x brighter than the night)
	GroundGlow = FMath::Lerp(1.7f, 0.55f, L.NightK);
	for (UMaterialInstanceDynamic* M : GroundRings)
	{
		if (M)
		{
			M->SetScalarParameterValue(TEXT("Glow"), GroundGlow);
		}
	}
	// moonlit sand is the palest ground: dimmed at night so it does not outshine the village (M_VillageGround SandNight)
	GroundMat->SetScalarParameterValue(TEXT("SandNight"), L.NightK);

	for (FTorch& T : Torches)
	{
		if (T.bLit)
		{
			const float Energy = 1.5f + 0.25f * FMath::Sin(Clock * 13.0 + T.Pos.X) + 0.15f * FMath::Sin(Clock * 29.0);
			T.Light->SetIntensity(Look::TORCH_CD * Energy / 1.5f * L.NightK);
			// by day the torches stand unlit (gameplay bLit untouched), except in the chapter's afternoon, from the
			// torch task on: the village lights them for the night
			T.Flame->SetVisibility(L.NightK > 0.01f || (Mode == EPlayMode::Day && Day.Step >= EStep::Torch));
		}
	}
	for (FHouse& H : Houses)
	{
		if (H.WinLight && (H.State == EHouseState::Awake || H.bLamp))
		{
			// a lamp lit at sunset shines out against the low sun (the night's lanterns follow NightK)
			const float K = Mode == EPlayMode::Day && H.bLamp ? 1.8f : L.NightK;
			H.WinLight->SetIntensity(Look::WINDOW_CD * K);
		}
	}

	BeatFlash = MoveToward(BeatFlash, 0.0f, Dt * 4.0f);
	DrumPunch *= FMath::Exp(-9.75f * Dt);
	if (DrumMesh)
	{
		// a beat squashes the drum a little: wider at the head, from its base on the ground
		DrumMesh->SetWorldScale3D(FVector(1.0 + 0.05 * DrumPunch, 1.0 + 0.05 * DrumPunch, 1.0 - 0.04 * DrumPunch) * Look::DRUM_TALL);
	}
	DrumLight->SetIntensity((Look::DRUM_CD + Look::DRUM_BEAT_CD * BeatFlash) * L.NightK);
	Bell.Punch = MoveToward(Bell.Punch, 0.0f, Dt * 5.0f);
	Bell.Swing->SetRelativeRotation(FRotator(-FMath::RadiansToDegrees(0.35f * Bell.Punch * FMath::Sin(Clock * 20.0)), 0.0, 0.0));   // pitch: about the beam
}
