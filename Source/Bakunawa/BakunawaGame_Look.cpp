// The eclipse look: everything that follows the MOON bar (moon, moonlight, sky, fog, sea) plus the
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
#include "Materials/MaterialInstanceDynamic.h"

namespace Look
{
	// light levels (calibrated against screenshots; manual exposure, bias 0)
	constexpr float MOON_LUX_FULL = 1.4f;      // spike energy 0.55
	constexpr float MOON_LUX_EATEN = 0.4f;     // spike energy 0.15
	constexpr float SKY_LIGHT = 6.0f;           // lifts shadows to deep blue (the sky dome itself is very dark)
	constexpr float TORCH_CD = 22.0f;          // at the spike's energy 1.5; small warm pools, the sleeping village stays moonlit
	constexpr float WINDOW_CD = 10.0f;
	constexpr float DRUM_CD = 6.0f;
	constexpr float DRUM_BEAT_CD = 26.0f;
	constexpr float PAINT = 0.8f;

	struct FStop { FLinearColor Top, Horizon; };

	static FLinearColor Hex(const TCHAR* H) { return FLinearColor::FromSRGBColor(FColor::FromHex(H)); }

	/** Sky palette along the eclipse: 0 start, 0.5 middle, 1 late. */
	static FStop Palette(float E)
	{
		static const FStop S0{ Hex(TEXT("0e1a3a")), Hex(TEXT("3a4a78")) };
		static const FStop S1{ Hex(TEXT("120c2c")), Hex(TEXT("4a1a48")) };
		static const FStop S2{ Hex(TEXT("14040a")), Hex(TEXT("8a1020")) };
		if (E < 0.5f)
		{
			const float U = E / 0.5f;
			return { FMath::Lerp(S0.Top, S1.Top, U), FMath::Lerp(S0.Horizon, S1.Horizon, U) };
		}
		const float U = (E - 0.5f) / 0.5f;
		return { FMath::Lerp(S1.Top, S2.Top, U), FMath::Lerp(S1.Horizon, S2.Horizon, U) };
	}
}

void ABakunawaGame::UpdateLook(float Dt)
{
	const float E = FMath::Clamp(Eaten, 0.0f, 1.0f);
	const FLinearColor MoonCol = FMath::Lerp(FLinearColor(1.0f, 0.96f, 0.82f), FLinearColor(0.8f, 0.16f, 0.08f), E);
	MoonMat->SetScalarParameterValue(TEXT("Bite"), E);
	MoonMat->SetVectorParameterValue(TEXT("Col"), MoonCol);

	MoonLight->SetLightColor(FMath::Lerp(FLinearColor(0.75f, 0.82f, 1.0f), FLinearColor(0.9f, 0.3f, 0.25f), E));
	MoonLight->SetIntensity(FMath::Lerp(Look::MOON_LUX_FULL, Look::MOON_LUX_EATEN, E));

	const Look::FStop P = Look::Palette(E);
	SkyMat->SetVectorParameterValue(TEXT("Top"), P.Top);
	SkyMat->SetVectorParameterValue(TEXT("Horizon"), P.Horizon);
	SkyMat->SetVectorParameterValue(TEXT("Below"), P.Top * 0.35f);
	SkyMat->SetVectorParameterValue(TEXT("Glow"), MoonCol * FMath::Lerp(0.5f, 0.8f, E));
	SkyMat->SetVectorParameterValue(TEXT("Band"), P.Horizon * 0.35f);
	SkyLight->SetIntensity(Look::SKY_LIGHT);
	Fog->SetFogInscatteringColor(P.Horizon * 0.6f);
	Fog->SetVolumetricFogAlbedo(FMath::Lerp(FLinearColor(FColor(200, 210, 255)), FLinearColor(FColor(255, 150, 140)), E).ToFColor(true));

	SeaMat->SetVectorParameterValue(TEXT("Deep"), FMath::Lerp(FLinearColor(0.02f, 0.05f, 0.10f), FLinearColor(0.05f, 0.012f, 0.02f), E));
	SeaMat->SetVectorParameterValue(TEXT("Tint"), FMath::Lerp(FLinearColor(0.05f, 0.10f, 0.18f), FLinearColor(0.14f, 0.03f, 0.05f), E));

	FPostProcessSettings& S = Post->Settings;
	S.bOverride_SceneColorTint = true;
	S.SceneColorTint = FMath::Lerp(FLinearColor::White, FLinearColor(1.0f, 0.86f, 0.86f), E);
	if (PaintMat)
	{
		PaintMat->SetScalarParameterValue(TEXT("Strength"), Look::PAINT);
	}

	for (FTorch& T : Torches)
	{
		if (T.bLit)
		{
			const float Energy = 1.5f + 0.25f * FMath::Sin(Clock * 13.0 + T.Pos.X) + 0.15f * FMath::Sin(Clock * 29.0);
			T.Light->SetIntensity(Look::TORCH_CD * Energy / 1.5f);
		}
	}
	for (FHouse& H : Houses)
	{
		if (H.WinLight && H.State == EHouseState::Awake)
		{
			H.WinLight->SetIntensity(Look::WINDOW_CD);
		}
	}

	BeatFlash = MoveToward(BeatFlash, 0.0f, Dt * 4.0f);
	DrumPunch *= FMath::Exp(-9.75f * Dt);
	DrumMesh->SetWorldScale3D(FVector(2.2 * (1.0 + 0.08 * DrumPunch), 2.2 * (1.0 + 0.08 * DrumPunch), 1.4 * (1.0 + 0.15 * DrumPunch)));
	DrumLight->SetIntensity(Look::DRUM_CD + Look::DRUM_BEAT_CD * BeatFlash);
	Drummer->SetWorldLocation(G2U(FVector(0, 0.85 + 0.15 * BeatFlash, 11.2)));
	Bell.Punch = MoveToward(Bell.Punch, 0.0f, Dt * 5.0f);
	Bell.Mesh->SetRelativeRotation(FRotator(0, 0, -FMath::RadiansToDegrees(0.35f * Bell.Punch * FMath::Sin(Clock * 20.0))));
}
