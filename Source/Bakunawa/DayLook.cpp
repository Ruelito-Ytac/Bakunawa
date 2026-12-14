#include "DayLook.h"
#include "Tune.h"

namespace DayLook
{
	namespace
	{
		FLinearColor Hex(const TCHAR* H) { return FLinearColor::FromSRGBColor(FColor::FromHex(H)); }

		FLinearColor Lerp(const FLinearColor& A, const FLinearColor& B, float U) { return A + (B - A) * U; }

		/** Direction the light travels, from a direction toward the light (Godot). */
		FVector From(const FVector& TowardLight) { return -TowardLight.GetSafeNormal(); }

		/** Night sky stops along the eclipse: 0 start, 0.5 middle, 1 late (the look-pass-1 palette). */
		void NightSky(float E, FLinearColor& Top, FLinearColor& Horizon)
		{
			static const FLinearColor T0 = Hex(TEXT("0e1a3a")), H0 = Hex(TEXT("3a4a78"));
			static const FLinearColor T1 = Hex(TEXT("120c2c")), H1 = Hex(TEXT("4a1a48"));
			static const FLinearColor T2 = Hex(TEXT("14040a")), H2 = Hex(TEXT("8a1020"));
			if (E < 0.5f)
			{
				Top = Lerp(T0, T1, E / 0.5f);
				Horizon = Lerp(H0, H1, E / 0.5f);
			}
			else
			{
				Top = Lerp(T1, T2, (E - 0.5f) / 0.5f);
				Horizon = Lerp(H1, H2, (E - 0.5f) / 0.5f);
			}
		}

		FLightSet Night(float E)
		{
			FLightSet L;
			L.LightDirG = From(Tune::MOON_POS);
			L.LightColor = Lerp(FLinearColor(0.75f, 0.82f, 1.0f), FLinearColor(0.9f, 0.3f, 0.25f), E);
			L.LightLux = FMath::Lerp(1.9f, 0.55f, E);
			NightSky(E, L.SkyTop, L.SkyHorizon);
			L.SkyBelow = L.SkyTop * 0.35f;
			const FLinearColor MoonCol = Lerp(FLinearColor(1.0f, 0.96f, 0.82f), FLinearColor(0.8f, 0.16f, 0.08f), E);
			L.SkyGlow = MoonCol * FMath::Lerp(0.5f, 0.8f, E);
			L.GlowSize = 60.0f;
			L.Band = L.SkyHorizon * 0.35f;
			L.Clouds = 0.0f;
			L.Stars = 1.0f;
			L.Moon = 1.0f;
			L.SkyLight = 5.25f;
			L.FogColor = L.SkyHorizon * 1.3f + FLinearColor(0.004f, 0.006f, 0.012f);
			L.FogDensity = 0.05f;
			L.Mist = 0.02f;
			L.Shafts = 0.15f;
			L.FogFalloff = 0.12f;
			L.FogAlbedo = Lerp(FLinearColor(FColor(200, 210, 255)), FLinearColor(FColor(255, 150, 140)), E);
			L.FogExtinction = 0.35f;              // thin volumetric fog: a moon halo, not a milky sea
			L.Exposure = 0.0f;
			L.SeaDeep = Lerp(FLinearColor(0.02f, 0.05f, 0.10f), FLinearColor(0.05f, 0.012f, 0.02f), E);
			L.SeaTint = Lerp(FLinearColor(0.05f, 0.10f, 0.18f), FLinearColor(0.14f, 0.03f, 0.05f), E);
			L.SceneTint = Lerp(FLinearColor::White, FLinearColor(1.0f, 0.86f, 0.86f), E);
			L.NightK = 1.0f;
			L.Saturation = FMath::Lerp(1.12f, 1.2f, E);   // the red eats the colour less than it eats the light
			L.Contrast = 1.08f;
			L.Gain = FLinearColor(0.94f, 0.98f, 1.08f);   // cool moonlight
			L.ShadowLift = 1.0f;                           // night is meant to be dark
			L.ShadowSat = 1.0f;
			return L;
		}

		FLightSet Morning()
		{
			FLightSet L;
			L.LightDirG = From(FVector(-0.8, 0.27, -0.5));     // low sun over the left end of the bay
			L.LightColor = FLinearColor(1.0f, 0.80f, 0.58f);
			L.LightLux = 5.0f;
			L.SkyTop = Hex(TEXT("4f8fd8"));
			L.SkyHorizon = Hex(TEXT("f3d3a8"));
			L.SkyBelow = Hex(TEXT("9fb3bf"));
			L.SkyGlow = FLinearColor(1.0f, 0.75f, 0.45f) * 0.8f;
			L.GlowSize = 12.0f;
			L.Band = FLinearColor(0.25f, 0.18f, 0.12f);
			L.Clouds = 0.5f;
			L.CloudColor = FLinearColor(1.0f, 0.88f, 0.78f);
			L.SkyLight = 2.3f;
			// thin: the chapter's morning looks toward the low sun over the sea (a thick haze went white there)
			L.FogColor = Hex(TEXT("e8d2b4")) * 0.6f;
			L.FogDensity = 0.012f;
			L.FogFalloff = 0.2f;
			L.Mist = 0.02f;
			L.Shafts = 0.3f;
			L.FogAlbedo = FLinearColor(1.0f, 0.93f, 0.85f);
			L.FogExtinction = 0.35f;
			L.Exposure = 0.0f;
			L.SeaDeep = FLinearColor(0.03f, 0.10f, 0.15f);
			L.SeaTint = FLinearColor(0.10f, 0.28f, 0.34f);
			L.NightK = 0.0f;
			L.Saturation = 1.18f;
			L.Contrast = 1.06f;
			L.Gain = FLinearColor(1.05f, 1.0f, 0.95f);    // warm low sun
			L.ShadowLift = 1.9f;
			L.ShadowSat = 0.85f;
			return L;
		}

		FLightSet Afternoon()
		{
			FLightSet L;
			L.LightDirG = From(FVector(0.5, 0.75, -0.43));     // high sun over the sea: the house fronts are lit
			L.LightColor = FLinearColor(1.0f, 0.94f, 0.84f);
			L.LightLux = 5.5f;
			L.SkyTop = Hex(TEXT("3f7fd6"));
			L.SkyHorizon = Hex(TEXT("b9dcf2"));
			L.SkyBelow = Hex(TEXT("7fa6bd"));
			L.SkyGlow = FLinearColor(1.0f, 0.95f, 0.8f) * 0.5f;
			L.GlowSize = 16.0f;
			L.Band = FLinearColor(0.08f, 0.1f, 0.12f);
			L.Clouds = 0.5f;
			L.CloudColor = FLinearColor(1.0f, 1.0f, 1.0f);
			L.SkyLight = 2.2f;
			L.FogColor = Hex(TEXT("b9dcf2")) * 0.7f;
			L.FogDensity = 0.015f;
			L.FogFalloff = 0.15f;
			L.Shafts = 0.4f;
			L.FogAlbedo = FLinearColor(0.95f, 0.97f, 1.0f);
			L.FogExtinction = 0.4f;
			L.Exposure = -0.8f;
			L.SeaDeep = FLinearColor(0.02f, 0.12f, 0.18f);
			L.SeaTint = FLinearColor(0.06f, 0.34f, 0.42f);
			L.NightK = 0.0f;
			L.Saturation = 1.22f;
			L.Contrast = 1.08f;
			L.Gain = FLinearColor(1.02f, 1.0f, 0.97f);
			L.ShadowLift = 2.1f;
			L.ShadowSat = 0.85f;
			return L;
		}

		FLightSet Dusk()
		{
			FLightSet L;
			L.LightDirG = From(FVector(0.6, 0.08, -0.8));      // the sun setting into the sea, right of the bay
			L.LightColor = FLinearColor(1.0f, 0.52f, 0.28f);
			L.LightLux = 2.8f;
			L.SkyTop = Hex(TEXT("3a2f6e"));
			L.SkyHorizon = Hex(TEXT("f08a4a"));
			L.SkyBelow = Hex(TEXT("4a3550"));
			L.SkyGlow = FLinearColor(1.0f, 0.5f, 0.25f) * 0.9f;
			L.GlowSize = 8.0f;
			L.Band = FLinearColor(0.35f, 0.12f, 0.08f);
			L.Clouds = 0.4f;
			L.CloudColor = FLinearColor(1.0f, 0.58f, 0.45f);
			L.Stars = 0.3f;
			L.Moon = 1.0f;
			L.SkyLight = 2.3f;
			L.FogColor = Hex(TEXT("c0705a")) * 0.6f;
			L.FogDensity = 0.03f;
			L.FogFalloff = 0.15f;
			L.Mist = 0.03f;
			L.Shafts = 0.15f;
			L.FogAlbedo = FLinearColor(1.0f, 0.8f, 0.7f);
			L.FogExtinction = 0.5f;
			L.Exposure = 0.2f;
			L.SeaDeep = FLinearColor(0.05f, 0.05f, 0.10f);
			L.SeaTint = FLinearColor(0.25f, 0.14f, 0.16f);
			L.SceneTint = FLinearColor(1.0f, 0.95f, 0.92f);
			L.NightK = 0.5f;
			L.Saturation = 1.2f;
			L.Contrast = 1.1f;
			L.Gain = FLinearColor(1.06f, 0.98f, 0.94f);
			L.ShadowLift = 1.5f;
			L.ShadowSat = 0.9f;
			return L;
		}
	}

	// Sky light strengths: look pass 4's were set while the sky light lit nothing (ground grill, 2026-12-14:
	// BakunawaGame_World.cpp BuildEnv). With it working, shade is a cool fill instead of black: night is 0.7 of the old
	// value, the day about 0.9 (shaded grass at about a quarter of sunlit grass; twice that bleached the sand).
	FLightSet Preset(ETime T, float Eaten)
	{
		switch (T)
		{
		case ETime::Morning: return Morning();
		case ETime::Afternoon: return Afternoon();
		case ETime::Dusk: return Dusk();
		default: return Night(FMath::Clamp(Eaten, 0.0f, 1.0f));
		}
	}

	FLightSet Blend(const FLightSet& A, const FLightSet& B, float U)
	{
		if (U <= 0.0f)
		{
			return A;
		}
		if (U >= 1.0f)
		{
			return B;
		}
		auto F = [U](float X, float Y) { return FMath::Lerp(X, Y, U); };
		auto C = [U](const FLinearColor& X, const FLinearColor& Y) { return X + (Y - X) * U; };
		FLightSet L;
		L.LightDirG = FMath::Lerp(A.LightDirG, B.LightDirG, double(U)).GetSafeNormal();
		L.LightColor = C(A.LightColor, B.LightColor);
		L.LightLux = F(A.LightLux, B.LightLux);
		L.SkyTop = C(A.SkyTop, B.SkyTop);
		L.SkyHorizon = C(A.SkyHorizon, B.SkyHorizon);
		L.SkyBelow = C(A.SkyBelow, B.SkyBelow);
		L.SkyGlow = C(A.SkyGlow, B.SkyGlow);
		L.Band = C(A.Band, B.Band);
		L.GlowSize = F(A.GlowSize, B.GlowSize);
		L.Clouds = F(A.Clouds, B.Clouds);
		L.CloudColor = C(A.CloudColor, B.CloudColor);
		L.Stars = F(A.Stars, B.Stars);
		L.Moon = F(A.Moon, B.Moon);
		L.SkyLight = F(A.SkyLight, B.SkyLight);
		L.FogColor = C(A.FogColor, B.FogColor);
		L.FogDensity = F(A.FogDensity, B.FogDensity);
		L.FogFalloff = F(A.FogFalloff, B.FogFalloff);
		L.Mist = F(A.Mist, B.Mist);
		L.FogAlbedo = C(A.FogAlbedo, B.FogAlbedo);
		L.FogExtinction = F(A.FogExtinction, B.FogExtinction);
		L.Exposure = F(A.Exposure, B.Exposure);
		L.SeaDeep = C(A.SeaDeep, B.SeaDeep);
		L.SeaTint = C(A.SeaTint, B.SeaTint);
		L.SceneTint = C(A.SceneTint, B.SceneTint);
		L.NightK = F(A.NightK, B.NightK);
		L.Shafts = F(A.Shafts, B.Shafts);
		L.Saturation = F(A.Saturation, B.Saturation);
		L.Contrast = F(A.Contrast, B.Contrast);
		L.Gain = C(A.Gain, B.Gain);
		L.ShadowLift = F(A.ShadowLift, B.ShadowLift);
		L.ShadowSat = F(A.ShadowSat, B.ShadowSat);
		return L;
	}

	const TCHAR* Name(ETime T)
	{
		switch (T)
		{
		case ETime::Morning: return TEXT("morning");
		case ETime::Afternoon: return TEXT("afternoon");
		case ETime::Dusk: return TEXT("dusk");
		default: return TEXT("night");
		}
	}

	bool Parse(const FString& S, ETime& Out)
	{
		for (ETime T : { ETime::Morning, ETime::Afternoon, ETime::Dusk, ETime::Night })
		{
			if (S.Equals(Name(T), ESearchCase::IgnoreCase))
			{
				Out = T;
				return true;
			}
		}
		return false;
	}
}
