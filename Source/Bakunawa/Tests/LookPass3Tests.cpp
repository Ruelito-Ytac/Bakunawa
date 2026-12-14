// Automation tests for look pass 3: times of day, fog budget, the house kit, walking around houses, dense plants.
// Run: Tools/run.ps1 -Tests -Filter Bakunawa.Look (or Bakunawa.Logic.HouseDetour)
#include "Misc/AutomationTest.h"
#include "DayLook.h"
#include "Dressing.h"
#include "Ground.h"
#include "Hills.h"
#include "HouseKit.h"
#include "Shore.h"
#include "VillageGeo.h"
#include "Tune.h"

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

// Fog you can see, never fog that hides the play area: caps on density and mist, sane exposure, torches either on or
// off outside dusk. Morning and night have mist low over the sea; night fog stays (the moonbeams need it).
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaLookFogBudget, "Bakunawa.Look.FogBudget", Pass3Flags)
bool FBakunawaLookFogBudget::RunTest(const FString&)
{
	struct FCase { ETime T; float E; };
	for (const FCase& C : { FCase{ ETime::Morning, 0 }, FCase{ ETime::Afternoon, 0 }, FCase{ ETime::Dusk, 0 },
		FCase{ ETime::Night, 0 }, FCase{ ETime::Night, 0.5f }, FCase{ ETime::Night, 1 } })
	{
		const DayLook::FLightSet L = DayLook::Preset(C.T, C.E);
		const FString N = FString::Printf(TEXT("%s eaten %.1f"), DayLook::Name(C.T), C.E);
		TestTrue(N + TEXT(": fog density <= 0.06"), L.FogDensity <= 0.06f);
		TestTrue(N + TEXT(": mist <= 0.12"), L.Mist <= 0.12f);
		TestTrue(N + TEXT(": exposure in [-2, 3]"), L.Exposure >= -2.0f && L.Exposure <= 3.0f);
		if (C.T != ETime::Dusk)
		{
			TestTrue(N + TEXT(": warm lights fully on or off"), L.NightK == 0.0f || L.NightK == 1.0f);
		}
		if (C.T == ETime::Night)
		{
			TestTrue(N + TEXT(": night fog visible"), L.FogDensity >= 0.02f);
			TestTrue(N + TEXT(": mist over the sea"), L.Mist > 0.0f);
		}
	}
	TestTrue(TEXT("morning mist over the sea"), DayLook::Preset(ETime::Morning, 0).Mist > 0.0f);
	return true;
}

namespace
{
	// distance between two axis-aligned ground rectangles (0 when they touch or overlap)
	double RectGap(const FVector& CA, const FVector2D& HA, const FVector& CB, const FVector2D& HB)
	{
		const double DX = FMath::Max(0.0, FMath::Abs(CA.X - CB.X) - HA.X - HB.X);
		const double DZ = FMath::Max(0.0, FMath::Abs(CA.Z - CB.Z) - HA.Y - HB.Y);
		return FMath::Sqrt(DX * DX + DZ * DZ);
	}
	double PointGap(const FVector& P, const HouseKit::FPlaced& H)
	{
		return RectGap(P, FVector2D::ZeroVector, H.Centre, H.Half);
	}
}

// The pack houses on the 12 spots: doors to the sea, every house at one scale (doors a head above the kids),
// 3 m between houses, torches, the bell and the drum clear, the door point outside the house.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaLookHouseFit, "Bakunawa.Look.HouseFit", Pass3Flags)
bool FBakunawaLookHouseFit::RunTest(const FString&)
{
	TArray<HouseKit::FPlaced> Hs;
	TSet<int32> Used;
	int32 Witches = 0;
	for (int32 I = 0; I < 12; ++I)
	{
		const HouseKit::FPlaced H = HouseKit::Place(I);
		const HouseKit::FModel& M = HouseKit::Model(H.Model);
		const FVector2D Spot = Tune::HOUSE_SPOTS[I];
		Hs.Add(H);
		Used.Add(H.Model);
		Witches += H.Model == HouseKit::Witch ? 1 : 0;
		const FString W = FString::Printf(TEXT("spot %d"), I);
		TestTrue(W + TEXT(": a real house"), H.Half.X > 1.0 && H.Half.Y > 1.0);
		TestTrue(W + TEXT(": footprint fits (Half <= 4.2 x 4.8)"), H.Half.X <= 4.2 && H.Half.Y <= 4.8);
		TestTrue(W + TEXT(": yaw is a multiple of 90"), FMath::IsNearlyZero(FMath::Fmod(M.YawDeg, 90.0f)));
		TestTrue(W + TEXT(": every house at one scale"), FMath::IsNearlyEqual(M.Scale, HouseKit::Model(0).Scale));
		TestTrue(W + TEXT(": |DoorX| <= 1.5"), FMath::Abs(M.DoorX) <= 1.5f);
		TestTrue(W + TEXT(": front wall at spot.z - 1.8"), FMath::IsNearlyEqual(H.Centre.Z - H.Half.Y, Spot.Y - 1.8, 0.01));
		TestTrue(W + TEXT(": door point"), H.Door.Equals(FVector(H.Centre.X + M.DoorX, 0.0, Spot.Y - 3.0), 0.01));
		TestTrue(W + TEXT(": centred on the spot"), FMath::IsNearlyEqual(H.Centre.X, Spot.X, 0.01));
		TestTrue(W + TEXT(": the door point is >= 1 m outside the house"), PointGap(H.Door, H) >= 1.0);
		for (const FVector& T : Tune::TORCH_SPOTS)
		{
			TestTrue(W + TEXT(": torches >= 1 m away"), PointGap(T, H) >= 1.0);
		}
		TestTrue(W + TEXT(": the bell is clear"), PointGap(Tune::BELL_POS, H) >= 3.0);
		TestTrue(W + TEXT(": the drum is clear"), PointGap(FVector(0, 0, 10.2), H) >= 2.6);
		TestTrue(W + TEXT(": InFootprint inside"), HouseKit::InFootprint(H.Centre, 0.0f));
	}
	for (int32 I = 0; I < 12; ++I)
	{
		for (int32 J = I + 1; J < 12; ++J)
		{
			TestTrue(FString::Printf(TEXT("houses %d and %d are >= 3 m apart"), I, J), RectGap(Hs[I].Centre, Hs[I].Half, Hs[J].Centre, Hs[J].Half) >= 3.0);
		}
	}
	for (int32 I = 0; I < 11; ++I)
	{
		if (I != 5)   // 5 ends row 1, 6 starts row 2
		{
			TestTrue(FString::Printf(TEXT("neighbours %d and %d differ"), I, I + 1), Hs[I].Model != Hs[I + 1].Model);
		}
	}
	TestTrue(TEXT("at least 3 different models"), Used.Num() >= 3);
	TestTrue(TEXT("the witch house at most once"), Witches <= 1);
	TestFalse(TEXT("InFootprint: the plaza is open"), HouseKit::InFootprint(FVector(0, 0, 10.2), 0.5f));
	TestTrue(TEXT("InFootprint: the margin grows it"), HouseKit::InFootprint(Hs[0].Centre + FVector(Hs[0].Half.X + 0.3, 0, 0), 0.5f));
	return true;
}

// No plant, tree or prop of the dressing stands inside a pack house or blocks its door.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaLookDressingClearOfHouses, "Bakunawa.Look.DressingClearOfHouses", Pass3Flags)
bool FBakunawaLookDressingClearOfHouses::RunTest(const FString&)
{
	int32 Inside = 0, OnDoor = 0;
	for (const Dressing::FDressItem& It : Dressing::Layout())
	{
		const float R = FMath::Max(0.3f, Dressing::Info(It.Kind).Radius * It.Scale);
		Inside += HouseKit::InFootprint(It.PosG, R) ? 1 : 0;
		for (int32 I = 0; I < 12; ++I)
		{
			OnDoor += FVector2D(It.PosG.X - HouseKit::Place(I).Door.X, It.PosG.Z - HouseKit::Place(I).Door.Z).Size() < Tune::WAKE_R + R ? 1 : 0;
		}
	}
	TestEqual(TEXT("dressing items inside a house"), Inside, 0);
	TestEqual(TEXT("dressing items on a door disc"), OnDoor, 0);
	// the windmill and the woodmill: beyond the camera's reach, nothing grows through them
	TestEqual(TEXT("two landmarks"), Dressing::Landmarks().Num(), 2);
	for (const Dressing::FLandmark& L : Dressing::Landmarks())
	{
		TestTrue(TEXT("a landmark is beyond the camera's reach"),
			FMath::Abs(L.PosG.X) - L.KeepR > Dressing::CAMERA_SIDE_X || L.PosG.Z - L.KeepR > Dressing::CAMERA_BACK_Z);
		TestFalse(TEXT("IsClear: a landmark"), Dressing::IsClear(L.PosG + FVector(L.KeepR - 0.5, 0, 0), 0.3f));
		int32 Through = 0;
		for (const Dressing::FDressItem& It : Dressing::Layout())
		{
			const float R = FMath::Max(0.3f, Dressing::Info(It.Kind).Radius * It.Scale);
			Through += FVector2D(It.PosG.X - L.PosG.X, It.PosG.Z - L.PosG.Z).Size() < L.KeepR + R ? 1 : 0;
		}
		TestEqual(TEXT("dressing items through a landmark"), Through, 0);
	}
	for (int32 I = 0; I < 12; ++I)
	{
		const HouseKit::FPlaced H = HouseKit::Place(I);
		TestFalse(TEXT("IsClear: inside a house"), Dressing::IsClear(H.Centre + FVector(H.Half.X - 0.2, 0, H.Half.Y - 0.2), 0.3f));
		TestFalse(TEXT("IsClear: a door disc"), Dressing::IsClear(H.Door, 0.3f));
	}
	return true;
}

// Bots and villagers walk around the pack houses: from anywhere in the village to every door, torch, banging-row
// spot and the back of every house, 0.25 m steps toward Detour, never through a house.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaLogicHouseDetour, "Bakunawa.Logic.HouseDetour", Pass3Flags)
bool FBakunawaLogicHouseDetour::RunTest(const FString&)
{
	// a segment that misses every house
	const FVector A(0, 0, 4), B(0, 0, 9);
	TestEqual(TEXT("clear segment: To exactly"), HouseKit::Detour(A, B, 0.6f), B);
	// straight through house 0
	const HouseKit::FPlaced H0 = HouseKit::Place(0);
	const FVector Front = H0.Centre - FVector(0, 0, H0.Half.Y + 2.0), Back = H0.Centre + FVector(0, 0, H0.Half.Y + 2.0);
	const FVector D = HouseKit::Detour(Front, Back, 0.6f);
	TestFalse(TEXT("through house 0: the detour point is outside"), HouseKit::InFootprint(D, 0.6f));
	bool bCross = false;
	for (float U = 0.0f; U <= 1.0f; U += 0.01f)
	{
		bCross |= HouseKit::InFootprint(FMath::Lerp(Front, D, U), 0.0f);
	}
	TestFalse(TEXT("through house 0: From -> detour point crosses no house"), bCross);

	// the walk test
	TArray<FVector> Targets;
	for (int32 I = 0; I < 12; ++I)
	{
		const HouseKit::FPlaced H = HouseKit::Place(I);
		Targets.Add(H.Door);
		Targets.Add(FVector(H.Centre.X, 0, H.Centre.Z + H.Half.Y + 1.5));
	}
	for (const FVector& T : Tune::TORCH_SPOTS)
	{
		Targets.Add(FVector(T.X, 0, T.Z));
	}
	for (float X = -38.0f; X <= 38.0f; X += 6.0f)
	{
		Targets.Add(FVector(X, 0, 5.6));
	}
	int32 Walks = 0, Inside = 0, Short = 0;
	FString FirstFail;
	for (float SX = -40.0f; SX <= 40.0f; SX += 4.0f)
	{
		for (float SZ = 0.0f; SZ <= 34.0f; SZ += 4.0f)
		{
			const FVector Start(SX, 0, SZ);
			if (HouseKit::InFootprint(Start, 0.0f))
			{
				continue;
			}
			for (const FVector& T : Targets)
			{
				if (HouseKit::InFootprint(T, 0.0f))
				{
					continue;
				}
				++Walks;
				FVector P = Start;
				bool bIn = false;
				for (int32 K = 0; K < 600 && FVector::Dist(P, T) > 0.5f; ++K)
				{
					const FVector W = HouseKit::Detour(P, T, 0.6f);
					const FVector Step = W - P;
					P += Step.GetSafeNormal() * FMath::Min(0.25, Step.Size());
					bIn |= HouseKit::InFootprint(P, 0.0f);
				}
				Inside += bIn ? 1 : 0;
				Short += FVector::Dist(P, T) > 0.5f ? 1 : 0;
				if ((bIn || FVector::Dist(P, T) > 0.5f) && FirstFail.IsEmpty())
				{
					FirstFail = FString::Printf(TEXT("(%.0f,%.0f) -> (%.1f,%.1f) ended (%.1f,%.1f)%s"), Start.X, Start.Z, T.X, T.Z, P.X, P.Z, bIn ? TEXT(" through a house") : TEXT(""));
				}
			}
		}
	}
	if (!FirstFail.IsEmpty())
	{
		AddError(FString::Printf(TEXT("%d walks, first fail: %s"), Walks, *FirstFail));
	}
	TestTrue(TEXT("many walks"), Walks > 5000);
	TestEqual(TEXT("walks that went through a house"), Inside, 0);
	TestEqual(TEXT("walks that never arrived"), Short, 0);
	return true;
}

// A bot's target inside a house (a slam's escape point can land on one) is moved just outside it, and a bot sent
// there from any door arrives and settles instead of pressing against the wall (whole-branch review, Important 1).
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaLogicTargetsOutOfHouses, "Bakunawa.Logic.TargetsOutOfHouses", Pass3Flags)
bool FBakunawaLogicTargetsOutOfHouses::RunTest(const FString&)
{
	const FVector Free(0, 0, 5.6);
	TestTrue(TEXT("a free point stays"), HouseKit::OutOf(Free, 0.6f).Equals(Free));
	TArray<FVector> Inside;
	for (int32 I = 0; I < 12; ++I)
	{
		const HouseKit::FPlaced H = HouseKit::Place(I);
		const FVector C(H.Centre.X, 0, H.Centre.Z);
		Inside.Add(C);
		Inside.Add(C + FVector(H.Half.X - 0.3, 0, 0));
		Inside.Add(C - FVector(H.Half.X - 0.3, 0, 0));
		Inside.Add(C + FVector(0, 0, H.Half.Y - 0.3));
		Inside.Add(C - FVector(0, 0, H.Half.Y - 0.3));
		Inside.Add(C + FVector(H.Half.X + 0.4, 0, 0));   // in the margin, not the house
	}
	Inside.Add(FVector(-10.46, 0, 18.98));   // the review's case: a slam at house 2's door
	int32 Walks = 0, Stuck = 0;
	FString FirstFail;
	for (const FVector& Raw : Inside)
	{
		const FVector T = HouseKit::OutOf(Raw, 0.6f);
		if (!TestFalse(FString::Printf(TEXT("(%.1f,%.1f) moved out of every house"), Raw.X, Raw.Z), HouseKit::InFootprint(T, 0.6f)))
		{
			continue;
		}
		TestTrue(FString::Printf(TEXT("(%.1f,%.1f) moved out the nearest way"), Raw.X, Raw.Z), FVector::Dist(Raw, T) < 6.5);   // not through the house (a Large is 9.3 deep)
		for (int32 I = 0; I < 12; ++I)
		{
			FVector P = HouseKit::Place(I).Door;
			if (I == 2)
			{
				P = FVector(-11.0, 0, 11.55);   // the review's bot, banging beside house 2's door
			}
			++Walks;
			TArray<FVector> Trail;
			for (int32 K = 0; K < 700; ++K)
			{
				const FVector W = HouseKit::Detour(P, T, 0.6f);
				const FVector Step = W - P;
				if (W.Equals(T) && Step.Size() < 0.35)
				{
					break;   // Brain's stop rule
				}
				P += Step.GetSafeNormal() * FMath::Min(0.25, Step.Size());
				Trail.Add(P);
			}
			const bool bArrived = FVector::Dist(P, T) < 0.5f;
			const bool bSettled = Trail.Num() < 40 || FVector::Dist(Trail.Last(), Trail[Trail.Num() - 40]) > 0.3f || bArrived;
			if (!bArrived || !bSettled)
			{
				++Stuck;
				if (FirstFail.IsEmpty())
				{
					FirstFail = FString::Printf(TEXT("door %d -> (%.1f,%.1f) [raw (%.1f,%.1f)] ended (%.1f,%.1f)"), I, T.X, T.Z, Raw.X, Raw.Z, P.X, P.Z);
				}
			}
		}
	}
	if (!FirstFail.IsEmpty())
	{
		AddError(FirstFail);
	}
	TestTrue(TEXT("many walks"), Walks > 800);
	TestEqual(TEXT("walks that stalled short of the target"), Stuck, 0);
	return true;
}

// The StyleHex plants: a thick carpet of grass and flowers on the green ground outside the play area, only low tufts
// inside it (spaced out, off every gameplay spot), and nothing from the other packs.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaLookDenseFoliage, "Bakunawa.Look.DenseFoliage", Pass3Flags)
bool FBakunawaLookDenseFoliage::RunTest(const FString&)
{
	for (int32 K = 0; K < Dressing::Count; ++K)
	{
		if (Dressing::IsPlant(K))
		{
			TestTrue(FString::Printf(TEXT("plant kind %d is StyleHex"), K), FString(Dressing::Info(K).Path).StartsWith(TEXT("/Game/StyleHex_Studio/")));
		}
	}
	const TArray<Dressing::FDressItem> Items = Dressing::Layout();
	auto InPlay = [](const FVector& P) { return FMath::Abs(P.X) <= 42.5 && P.Z <= 36.5; };
	int32 Carpet = 0, OffGreen = 0, TallInside = 0, OnSpot = 0;
	TArray<FVector> Inside;
	for (const Dressing::FDressItem& It : Items)
	{
		if (!Dressing::IsPlant(It.Kind))
		{
			continue;
		}
		const Dressing::FKindInfo& K = Dressing::Info(It.Kind);
		if (Dressing::IsCarpet(It.Kind))
		{
			Carpet += InPlay(It.PosG) ? 0 : 1;
			// ground blend pass: the edge fringe and the stray tufts stand on and just outside the green (GrassAt 0.12+)
			OffGreen += Ground::GrassAt(It.PosG.X, It.PosG.Z) >= 0.1f ? 0 : 1;
		}
		if (InPlay(It.PosG))
		{
			TallInside += K.SizeM * It.Scale <= 0.6f ? 0 : 1;
			OnSpot += Dressing::IsClear(It.PosG, FMath::Max(0.3f, K.Radius * It.Scale)) ? 0 : 1;
			Inside.Add(It.PosG);
		}
	}
	TestTrue(FString::Printf(TEXT(">= 8000 grass + flower clumps outside the play area (%d)"), Carpet), Carpet >= 8000);
	TestEqual(TEXT("carpet clumps off the green ground"), OffGreen, 0);
	TestEqual(TEXT("plants taller than 0.6 m inside the play area"), TallInside, 0);
	TestEqual(TEXT("plants on a gameplay spot inside the play area"), OnSpot, 0);
	// (look pass 3 kept the play area's tufts 2 m apart; the ground blend pass lines every grass edge with clumps
	// instead: Bakunawa.Ground.Edges)
	TestTrue(TEXT("some tufts inside the play area"), Inside.Num() > 20);
	TestTrue(TEXT("GrassField: green behind the village"), Ground::GrassField(0, 45) >= 0.9f);
	TestTrue(TEXT("GrassAt: the drum's plaza is bare"), Ground::GrassAt(0, 10.2f) < 0.05f);
	TestTrue(TEXT("GrassField: green between the houses (look pass 5)"), Ground::GrassField(10, 18) >= 0.9f);
	TestTrue(TEXT("GrassField: green past the side"), Ground::GrassField(60, 10) >= 0.9f);
	return true;
}

// The clean grade that replaced the painterly filter: colour a bit richer than life, gentle contrast, a warm or cool
// tint per time of day, never a wild swing; the chapter's fades hit both ends.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaLookCleanGrade, "Bakunawa.Look.CleanGrade", Pass3Flags)
bool FBakunawaLookCleanGrade::RunTest(const FString&)
{
	for (ETime T : { ETime::Morning, ETime::Afternoon, ETime::Dusk, ETime::Night })
	{
		for (float E : { 0.0f, 1.0f })
		{
			const DayLook::FLightSet L = DayLook::Preset(T, E);
			const FString W = FString::Printf(TEXT("%s eaten %.0f"), DayLook::Name(T), E);
			TestTrue(W + TEXT(": saturation 1.0..1.4"), L.Saturation >= 1.0f && L.Saturation <= 1.4f);
			TestTrue(W + TEXT(": contrast 1.0..1.25"), L.Contrast >= 1.0f && L.Contrast <= 1.25f);
			TestTrue(W + TEXT(": gain 0.8..1.2"), L.Gain.R >= 0.8f && L.Gain.R <= 1.2f && L.Gain.G >= 0.8f && L.Gain.G <= 1.2f && L.Gain.B >= 0.8f && L.Gain.B <= 1.2f);
		}
	}
	TestTrue(TEXT("day shade is lifted, night shade is not"), DayLook::Preset(ETime::Afternoon, 0.0f).ShadowLift > 1.3f && DayLook::Preset(ETime::Morning, 0.0f).ShadowLift > 1.3f && DayLook::Preset(ETime::Night, 1.0f).ShadowLift == 1.0f);
	TestTrue(TEXT("day colour is rich"), DayLook::Preset(ETime::Afternoon, 0.0f).Saturation >= 1.1f && DayLook::Preset(ETime::Morning, 0.0f).Saturation >= 1.1f);
	const DayLook::FLightSet A = DayLook::Preset(ETime::Afternoon, 0.0f), N = DayLook::Preset(ETime::Night, 0.0f);
	TestTrue(TEXT("Blend 0 = A"), FMath::IsNearlyEqual(DayLook::Blend(A, N, 0.0f).Saturation, A.Saturation));
	TestTrue(TEXT("Blend 1 = B"), FMath::IsNearlyEqual(DayLook::Blend(A, N, 1.0f).Contrast, N.Contrast));
	return true;
}

// The far hills (look pass 4): never in the village, the bay or the near meadows (they stay under the land and the
// seabed there), and really hills far out (tall enough to show over the back trees through the fog).
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaLookFarHills, "Bakunawa.Look.FarHills", Pass3Flags)
bool FBakunawaLookFarHills::RunTest(const FString&)
{
	int32 Bad = 0, Low = 0;
	for (float X = -Hills::X_HALF; X <= Hills::X_HALF; X += 2.5f)
	{
		for (float Z = Hills::Z_MIN; Z <= Hills::Z_MAX; Z += 2.5f)
		{
			const float H = Hills::Height(X, Z);
			if (FMath::Abs(X) < 150.0f && Z < 100.0f && H > -4.5f)
			{
				if (++Bad <= 3) AddError(FString::Printf(TEXT("hill up at (%.0f, %.0f): %.1f m (village / bay / near meadow)"), X, Z, H));
			}
			if (Hills::Depth(X, Z) > 200.0f && H < 15.0f)
			{
				if (++Low <= 3) AddError(FString::Printf(TEXT("hill too low far out at (%.0f, %.0f): %.1f m"), X, Z, H));
			}
		}
	}
	// the headlands slope down into the sea and end under it: the mesh's sea-side edge is never a cliff you can see
	for (float X = -Hills::X_HALF; X <= Hills::X_HALF; X += 5.0f)
	{
		if (Hills::Height(X, Hills::Z_MIN) > Tune::SEA_Y - 3.0f)
		{
			if (++Bad <= 6) AddError(FString::Printf(TEXT("hill edge above the sea at (%.0f, %.0f): %.1f m"), X, Hills::Z_MIN, Hills::Height(X, Hills::Z_MIN)));
		}
	}
	TestTrue(TEXT("the land behind the back trees (z 120) is still low (< 8 m)"), Hills::Height(0.0f, 120.0f) < 8.0f);
	TestTrue(TEXT("never above 90 m"), Hills::Height(300.0f, 400.0f) < 90.0f && Hills::Height(-420.0f, 450.0f) < 90.0f);
	return true;
}

// The pebble shore (look pass 4): plenty of stones along the waterline and in the shallows, never on a dock's
// walkway or piles, never on the sand where swimmers climb out, and the big boulders only beside the village.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaLookPebbleShore, "Bakunawa.Look.PebbleShore", Pass3Flags)
bool FBakunawaLookPebbleShore::RunTest(const FString&)
{
	const TArray<Shore::FPebble> Ps = Shore::Pebbles();
	TestTrue(FString::Printf(TEXT("plenty of pebbles (%d)"), Ps.Num()), Ps.Num() >= 300);
	TArray<FVector> Climb;
	for (float X = -40.0f; X <= 40.0f; X += 0.5f)
	{
		Climb.Add(VillageGeo::ClimbPoint(FVector(X, Tune::SEA_Y, Shore::Waterline(X) - 1.5f)));
	}
	int32 Bad = 0;
	auto Fail = [&](const FString& W) { if (++Bad <= 6) AddError(W); };
	for (const Shore::FPebble& P : Ps)
	{
		const FVector& G = P.PosG;
		if (P.Kind < 0 || P.Kind >= Shore::PEBBLE_KINDS) Fail(FString::Printf(TEXT("kind %d"), P.Kind));
		const float Wl = Shore::Waterline(G.X);
		if (G.Z < Wl - 3.0f || G.Z > Wl + 1.5f) Fail(FString::Printf(TEXT("pebble at (%.1f, %.1f) off the waterline band (waterline %.1f)"), G.X, G.Z, Wl));
		for (float D : Tune::DOCK_XS)
		{
			if (FMath::Abs(G.X - D) < 2.6f + P.Size * 0.5f) Fail(FString::Printf(TEXT("pebble at x %.1f on the dock at %.0f"), G.X, D));
		}
		for (const FVector& C : Climb)
		{
			if (FVector2D(G.X - C.X, G.Z - C.Z).Size() < 1.5f)
			{
				Fail(FString::Printf(TEXT("pebble at (%.1f, %.1f) on the climb-out spot (%.1f, %.1f)"), G.X, G.Z, C.X, C.Z));
				break;
			}
		}
		if (P.Size > 1.0f && FMath::Abs(G.X) <= 44.0f) Fail(FString::Printf(TEXT("boulder (%.1f m) at x %.1f in front of the village"), P.Size, G.X));
		if (G.Y > Shore::BankHeight(G.X, G.Z) + 0.01f) Fail(FString::Printf(TEXT("pebble at (%.1f, %.1f) floating"), G.X, G.Z));
	}
	return true;
}

// Colourful trees (look pass 4, the user's reference): about one tree in five has red, pink or golden leaves, in
// clusters (a coloured tree has a coloured neighbour), and only trees ever get a tint.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaLookColourTrees, "Bakunawa.Look.ColourTrees", Pass3Flags)
bool FBakunawaLookColourTrees::RunTest(const FString&)
{
	const TArray<Dressing::FDressItem> Items = Dressing::Layout();
	TArray<FVector> Tinted;
	int32 Trees = 0, Kinds[Dressing::TINT_COUNT] = {};
	for (const Dressing::FDressItem& It : Items)
	{
		TestTrue(TEXT("tint in range"), It.Tint >= 0 && It.Tint < Dressing::TINT_COUNT);
		if (!Dressing::IsTree(It.Kind))
		{
			if (It.Tint != 0) AddError(FString::Printf(TEXT("kind %d (not a tree) tinted"), It.Kind));
			continue;
		}
		++Trees;
		++Kinds[FMath::Clamp(It.Tint, 0, Dressing::TINT_COUNT - 1)];
		if (It.Tint != 0) Tinted.Add(It.PosG);
	}
	TestTrue(TEXT("there are trees"), Trees > 50);
	const float Frac = Trees > 0 ? float(Tinted.Num()) / Trees : 0.0f;
	TestTrue(FString::Printf(TEXT("15..30%% of trees coloured (%.0f%%)"), Frac * 100.0f), Frac >= 0.15f && Frac <= 0.30f);
	TestTrue(TEXT("all three colours used"), Kinds[Dressing::TINT_RED] > 0 && Kinds[Dressing::TINT_PINK] > 0 && Kinds[Dressing::TINT_GOLD] > 0);
	int32 Alone = 0;
	for (const FVector& P : Tinted)
	{
		bool bNeighbour = false;
		for (const FVector& Q : Tinted)
		{
			bNeighbour |= (&P != &Q) && FVector::Dist2D(FVector(P.X, P.Z, 0), FVector(Q.X, Q.Z, 0)) < 14.0f;
		}
		Alone += bNeighbour ? 0 : 1;
	}
	TestTrue(FString::Printf(TEXT("coloured trees stand in clusters (%d of %d alone)"), Alone, Tinted.Num()), Alone * 4 <= Tinted.Num());
	return true;
}

#endif
