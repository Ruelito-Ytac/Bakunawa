// Times of day: one light set per look (morning, afternoon, dusk, night), applied by ABakunawaGame::UpdateLook to the
// sun/moon light, the painted sky, the stars and moon, the fog, the sea and the post-process. Pure data, so it is
// tested (Bakunawa.Look.DayPresets, Bakunawa.Look.FogBudget). Night follows the MOON bar like before: silver-blue
// turning blood red as the moon is eaten.
#pragma once

#include "CoreMinimal.h"

namespace DayLook
{
	enum class ETime : uint8 { Morning, Afternoon, Dusk, Night };

	struct FLightSet
	{
		FVector LightDirG = FVector(0, -1, 0);   // unit, Godot space: the way the sun's / moon's light travels (Y < 0 = down)
		FLinearColor LightColor = FLinearColor::White;
		float LightLux = 1.0f;
		FLinearColor SkyTop = FLinearColor::Black, SkyHorizon = FLinearColor::Black, SkyBelow = FLinearColor::Black;
		FLinearColor SkyGlow = FLinearColor::Black, Band = FLinearColor::Black;
		float GlowSize = 60.0f;
		float Clouds = 0.0f;                     // 0 = clear .. 1 = full painted cloud cover
		FLinearColor CloudColor = FLinearColor::White;
		float Stars = 0.0f;                      // 0..1
		float Moon = 0.0f;                       // 0 hidden .. 1 shown
		float SkyLight = 1.0f;
		FLinearColor FogColor = FLinearColor::Black;
		float FogDensity = 0.0f, FogFalloff = 0.12f, Mist = 0.0f;
		FLinearColor FogAlbedo = FLinearColor::White;
		float FogExtinction = 0.6f;
		float Exposure = 0.0f;                   // post-process exposure bias, EV
		FLinearColor SeaDeep = FLinearColor::Black, SeaTint = FLinearColor::Black, SceneTint = FLinearColor::White;
		float NightK = 1.0f;                     // 0 day .. 1 night: torch flames, door lanterns, the drum lamp
		float Shafts = 0.0f;                     // light-shaft bloom (sunbeams / moonbeams when the light is in view)
		// colour grade (post-process): the clean, saturated look (no painterly filter)
		float Saturation = 0.0f;
		float Contrast = 0.0f;
		FLinearColor Gain = FLinearColor(0, 0, 0, 1);
		// the shade (ground grill): gain and saturation on the darkest tones only (the grade's "shadows" range), so shade
		// by day reads as cool, open colour instead of near-black green; 1 = untouched (night)
		float ShadowLift = 1.0f;
		float ShadowSat = 1.0f;
	};

	/** The look for a time of day; Eaten (0..1, the MOON bar) only matters at night. */
	FLightSet Preset(ETime T, float Eaten);

	/** Every field lerped from A (U = 0) to B (U = 1); the light direction stays a unit vector. */
	FLightSet Blend(const FLightSet& A, const FLightSet& B, float U);

	/** "morning" | "afternoon" | "dusk" | "night" (the -tod= argument). */
	bool Parse(const FString& S, ETime& Out);
	const TCHAR* Name(ETime T);
}
