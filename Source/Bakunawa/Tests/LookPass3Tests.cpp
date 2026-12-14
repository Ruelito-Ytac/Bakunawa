// Automation tests for look pass 3: times of day, fog budget, the house kit, walking around houses, dense plants.
// Run: Tools/run.ps1 -Tests -Filter Bakunawa.Look (or Bakunawa.Logic.HouseDetour)
#include "Misc/AutomationTest.h"
#include "DayLook.h"

#if WITH_AUTOMATION_TESTS

static constexpr EAutomationTestFlags Pass3Flags =
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter;

using DayLook::ETime;

// Four looks: a sun and clouds by day (no stars, no moon, no torch light), torches coming on at dusk, the moonlit
// night that still turns red as the moon is eaten. Blend must hit both ends exactly (the chapter fades between them).
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaLookDayPresets, "Bakunawa.Look.DayPresets", Pass3Flags)
bool FBakunawaLookDayPresets::RunTest(const FString&)
{
	const DayLook::FLightSet M = DayLook::Preset(ETime::Morning, 0.0f);
	const DayLook::FLightSet A = DayLook::Preset(ETime::Afternoon, 0.0f);
	const DayLook::FLightSet D = DayLook::Preset(ETime::Dusk, 0.0f);
	const DayLook::FLightSet N0 = DayLook::Preset(ETime::Night, 0.0f);
	const DayLook::FLightSet N1 = DayLook::Preset(ETime::Night, 1.0f);

	for (const DayLook::FLightSet* L : { &M, &A })
	{
		TestTrue(TEXT("day: the sun shines down"), L->LightDirG.Y < -0.2);
		TestEqual(TEXT("day: no stars"), L->Stars, 0.0f);
		TestEqual(TEXT("day: no moon"), L->Moon, 0.0f);
		TestEqual(TEXT("day: torches dark"), L->NightK, 0.0f);
		TestTrue(TEXT("day: painted clouds"), L->Clouds > 0.0f);
	}
	TestTrue(TEXT("the afternoon sun is higher than the morning sun"), -A.LightDirG.Y > -M.LightDirG.Y);
	TestTrue(TEXT("morning mist is thicker than afternoon haze"), M.FogDensity + M.Mist > A.FogDensity + A.Mist);
	TestTrue(TEXT("dusk: torches coming on"), D.NightK > 0.3f && D.NightK < 0.8f);
	TestEqual(TEXT("night: stars"), N0.Stars, 1.0f);
	TestEqual(TEXT("night: moon"), N0.Moon, 1.0f);
	TestEqual(TEXT("night: torches lit"), N0.NightK, 1.0f);
	TestEqual(TEXT("night: no clouds"), N0.Clouds, 0.0f);
	TestTrue(TEXT("eaten moon: redder light"), N1.LightColor.R / N1.LightColor.B > N0.LightColor.R / N0.LightColor.B);
	TestTrue(TEXT("eaten moon: redder horizon"), N1.SkyHorizon.R / N1.SkyHorizon.B > N0.SkyHorizon.R / N0.SkyHorizon.B);

	const DayLook::FLightSet B0 = DayLook::Blend(M, N0, 0.0f);
	const DayLook::FLightSet B1 = DayLook::Blend(M, N0, 1.0f);
	const DayLook::FLightSet Bh = DayLook::Blend(M, N0, 0.5f);
	TestEqual(TEXT("blend 0 = A: lux"), B0.LightLux, M.LightLux);
	TestEqual(TEXT("blend 0 = A: fog"), B0.FogDensity, M.FogDensity);
	TestTrue(TEXT("blend 0 = A: sky top"), B0.SkyTop.Equals(M.SkyTop, 1e-5f));
	TestTrue(TEXT("blend 0 = A: light dir"), B0.LightDirG.Equals(M.LightDirG, 1e-4));
	TestEqual(TEXT("blend 1 = B: lux"), B1.LightLux, N0.LightLux);
	TestEqual(TEXT("blend 1 = B: night k"), B1.NightK, N0.NightK);
	TestTrue(TEXT("blend 1 = B: sky top"), B1.SkyTop.Equals(N0.SkyTop, 1e-5f));
	TestTrue(TEXT("blend 1 = B: light dir"), B1.LightDirG.Equals(N0.LightDirG, 1e-4));
	TestEqual(TEXT("blend 0.5: fog midpoint"), Bh.FogDensity, 0.5f * (M.FogDensity + N0.FogDensity), 1e-5f);
	TestEqual(TEXT("blend keeps a unit light dir"), Bh.LightDirG.Size(), 1.0, 1e-4);

	for (ETime T : { ETime::Morning, ETime::Afternoon, ETime::Dusk, ETime::Night })
	{
		ETime Back = ETime::Night;
		TestTrue(FString::Printf(TEXT("parse %s"), DayLook::Name(T)), DayLook::Parse(DayLook::Name(T), Back) && Back == T);
	}
	ETime X = ETime::Night;
	TestFalse(TEXT("parse rejects noon"), DayLook::Parse(TEXT("noon"), X));
	return true;
}

#endif
