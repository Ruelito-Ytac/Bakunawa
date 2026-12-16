// Builds the village at runtime (main.gd: _build_env / _build_world / _build_* / _spawn_kids).
#include "BakunawaGame.h"
#include "BakunawaPlayerController.h"
#include "Dressing.h"
#include "Paths.h"
#include "HouseKit.h"
#include "Hills.h"
#include "Kid.h"
#include "KidAnim.h"
#include "Look.h"
#include "Mannequin.h"
#include "Shapes.h"
#include "VillageGeo.h"
#include "Shore.h"
#include "DockLayout.h"
#include "Tune.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "Engine/Texture2D.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "ProceduralMeshComponent.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "Kismet/GameplayStatics.h"

template <class T>
static T* AddComp(AActor* Owner, const FVector& LocU = FVector::ZeroVector)
{
	T* C = NewObject<T>(Owner);
	C->SetupAttachment(Owner->GetRootComponent());
	C->SetRelativeLocation(LocU);
	C->RegisterComponent();
	Owner->AddInstanceComponent(C);
	return C;
}

static void NoLumenCard(UPrimitiveComponent* C)
{
	C->SetCastShadow(false);
	C->bAffectDistanceFieldLighting = false;
	C->bAffectDynamicIndirectLighting = false;
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ABakunawaGame::ParseArgs()
{
	const TCHAR* Cmd = FCommandLine::Get();
	FParse::Value(Cmd, TEXT("sim="), Sim);
	FString ShotList;
	if (FParse::Value(Cmd, TEXT("shots="), ShotList, false))   // false: keep the commas
	{
		TArray<FString> Parts;
		ShotList.ParseIntoArray(Parts, TEXT(","));
		for (const FString& S : Parts)
		{
			Shots.Add(FCString::Atod(*S));
		}
	}
	FParse::Value(Cmd, TEXT("shotdir="), ShotDir);
	FParse::Value(Cmd, TEXT("shotview="), ShotView, false);   // false: keep the commas
	FParse::Value(Cmd, TEXT("speed="), Speed);
	if (FParse::Value(Cmd, TEXT("simout="), SimOut))
	{
		SimOut = FPaths::ConvertRelativePathToFull(SimOut);
	}
	Speed = FMath::Clamp(Speed, 0.1f, 20.0f);
	bCamFollow = FParse::Param(Cmd, TEXT("camfollow"));
	FParse::Value(Cmd, TEXT("swimat="), SwimAt);
	bFxGallery = FParse::Param(Cmd, TEXT("fxgallery"));
	// night-village checks: hurt a friend at T (-hurtfriend=T), then throw them in the sea (-flinghurt); hurt one as
	// THE CALL starts (-hurtatcall)
	FParse::Value(Cmd, TEXT("hurtfriend="), HurtFriendAt);
	bFlingHurt = FParse::Param(Cmd, TEXT("flinghurt"));
	bHurtAtCall = FParse::Param(Cmd, TEXT("hurtatcall"));
	bAnimGallery = FParse::Param(Cmd, TEXT("animgallery"));
	bSerpentGallery = FParse::Param(Cmd, TEXT("serpentgallery"));
	FParse::Value(Cmd, TEXT("meshgallery="), MeshGallery, false);   // false: keep the commas
	FString Tod;
	if (FParse::Value(Cmd, TEXT("tod="), Tod) && !DayLook::Parse(Tod, TimeOfDay))
	{
		UE_LOG(LogBakunawa, Warning, TEXT("-tod=%s: not morning|afternoon|dusk|night, staying at night"), *Tod);
	}
	if (!ShotDir.IsEmpty())
	{
		ShotDir = FPaths::ConvertRelativePathToFull(ShotDir);
		IFileManager::Get().MakeDirectory(*ShotDir, true);
	}
}

void ABakunawaGame::BuildEnv()
{
	// moonlight (direction from the moon to the village); colour/intensity driven by UpdateLook
	MoonLight = AddComp<UDirectionalLightComponent>(this);
	MoonLight->SetMobility(EComponentMobility::Movable);
	MoonLight->SetWorldRotation((G2U(FVector::ZeroVector) - G2U(Tune::MOON_POS)).Rotation());
	MoonLight->SetCastShadows(true);
	MoonLight->SetVolumetricScatteringIntensity(1.2f);   // beams in the volumetric fog
	MoonLight->SetAtmosphereSunLight(false);
	MoonLight->bEnableLightShaftBloom = true;            // sunbeams / moonbeams when the light is in view (scale per time of day)
	MoonLight->BloomThreshold = 0.05f;
	MoonLight->MarkRenderStateDirty();

	// ambient: the sky dome captured live (it uses an IsSky material)
	SkyLight = AddComp<USkyLightComponent>(this);
	SkyLight->SetMobility(EComponentMobility::Movable);
	SkyLight->SourceType = ESkyLightSourceType::SLS_CapturedScene;
	SkyLight->bRealTimeCapture = true;
	SkyLight->bLowerHemisphereIsBlack = false;
	SkyLight->SetLowerHemisphereColor(FLinearColor(0.02f, 0.03f, 0.06f));
	SkyLight->SetCastShadows(true);
	// AddComp registered the light before the lines above, and the renderer reads bRealTimeCapture only when it makes
	// the light's scene proxy: rebuild it (ground grill, 2026-12-14). Until then the light did a one-off capture, which
	// leaves out everything nearer than SkyDistanceThreshold (1.5 km) - the 900 m sky dome too - so it lit nothing
	// and every shadow was pure black.
	SkyLight->MarkRenderStateDirty();

	Fog = AddComp<UExponentialHeightFogComponent>(this, FVector(0, 0, -200));
	Fog->SetFogDensity(0.035f);
	Fog->SetFogHeightFalloff(0.12f);
	Fog->SetStartDistance(1500.0f);   // the play area near the camera stays crisp; the distance layers into haze
	Fog->SetFogCutoffDistance(60000.0f);   // stars and the sky dome stay clear
	Fog->SetVolumetricFog(true);
	Fog->SetVolumetricFogScatteringDistribution(0.65f);   // forward glow around the sun, moon and lamps
	Fog->SetVolumetricFogExtinctionScale(0.6f);
	Fog->SetVolumetricFogDistance(9000.0f);

	// post: fixed exposure (no eye adaptation), soft bloom on the bright bits only, a light vignette; the colour grade
	// is per time of day (UpdateLook). No painterly filter since look pass 4: the look is clean "realistic stylized".
	Post = AddComp<UPostProcessComponent>(this);
	Post->bUnbound = true;
	FPostProcessSettings& S = Post->Settings;
	S.bOverride_AutoExposureMethod = true;
	S.AutoExposureMethod = EAutoExposureMethod::AEM_Manual;
	S.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
	S.AutoExposureApplyPhysicalCameraExposure = false;
	S.bOverride_AutoExposureBias = true;
	S.AutoExposureBias = 0.0f;
	S.bOverride_BloomIntensity = true;
	S.BloomIntensity = 0.6f;
	S.bOverride_BloomThreshold = true;
	S.BloomThreshold = 1.0f;
	S.bOverride_VignetteIntensity = true;
	S.VignetteIntensity = 0.3f;
	S.bOverride_MotionBlurAmount = true;
	S.MotionBlurAmount = 0.0f;
	S.bOverride_FilmGrainIntensity = true;
	S.FilmGrainIntensity = 0.0f;

	// sky dome (900 m)
	SkyMat = UMaterialInstanceDynamic::Create(Shapes::Load(TEXT("/Game/Bakunawa/Materials/M_Sky.M_Sky")), this);
	SkyMat->SetVectorParameterValue(TEXT("GlowDir"), FLinearColor(G2U(Tune::MOON_POS).GetSafeNormal()));
	SkyDome = Shapes::AddMesh(this, nullptr, Shapes::SphereMesh(), FVector::ZeroVector, FVector(1800.0), FRotator::ZeroRotator, SkyMat);
	NoLumenCard(SkyDome);
	SkyDome->SetCastShadow(false);
	SkyDome->bVisibleInRealTimeSkyCaptures = true;

	// stars: 420 at 700 m (beyond the fog cutoff), same spread as the spike's 420 m shell
	StarMat = Shapes::Unlit(this, FLinearColor(0.85f, 0.88f, 1.0f), 4.0f);
	Stars = AddComp<UInstancedStaticMeshComponent>(this);
	Stars->SetStaticMesh(Shapes::SphereMesh());
	Stars->SetCastShadow(false);
	Stars->SetMaterial(0, StarMat);
	NoLumenCard(Stars);
	for (int32 I = 0; I < 420; ++I)
	{
		const float Yaw = FMath::FRandRange(-PI, PI);
		const float El = FMath::FRandRange(0.12f, 1.4f);
		const FVector D(FMath::Sin(Yaw) * FMath::Cos(El), FMath::Sin(El), -FMath::Cos(Yaw) * FMath::Cos(El));
		const float Sc = 2.0f * 0.7f * (700.0f / 420.0f) * FMath::FRandRange(0.5f, 1.3f);
		Stars->AddInstance(FTransform(FRotator::ZeroRotator, G2U(D * 700.0), FVector(Sc)));
	}
}

UProceduralMeshComponent* ABakunawaGame::MakeSea()
{
	// 800 x 800 m, 160 x 160 cells (the spike's PlaneMesh), both windings so it shows from above either way
	constexpr int32 Cells = 160;
	constexpr float Half = 40000.0f;
	TArray<FVector> V;
	TArray<int32> Tri;
	TArray<FVector> Nrm;
	TArray<FVector2D> Uv;
	V.Reserve((Cells + 1) * (Cells + 1));
	for (int32 J = 0; J <= Cells; ++J)
	{
		for (int32 I = 0; I <= Cells; ++I)
		{
			V.Add(FVector(-Half + 2.0f * Half * I / Cells, -Half + 2.0f * Half * J / Cells, 0.0f));
			Nrm.Add(FVector::UpVector);
			Uv.Add(FVector2D(float(I) / Cells, float(J) / Cells));
		}
	}
	for (int32 J = 0; J < Cells; ++J)
	{
		for (int32 I = 0; I < Cells; ++I)
		{
			const int32 A = J * (Cells + 1) + I, B = A + 1, C = A + Cells + 1, D = C + 1;
			Tri.Append({ A, B, C, B, D, C });
			Tri.Append({ A, C, B, B, C, D });
		}
	}
	UProceduralMeshComponent* Sea = AddComp<UProceduralMeshComponent>(this, G2U(FVector(0, Tune::SEA_Y, -120)));
	Sea->CreateMeshSection_LinearColor(0, V, Tri, Nrm, Uv, {}, {}, false);
	Sea->SetCastShadow(false);
	Sea->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	return Sea;
}

void ABakunawaGame::BakePathMask()
{
	// the paths baked into a mask the ground material reads (TPath): red Paths::Dist, green Paths::PavedDist (signed
	// metres from the edge, 0.5 + d / (2 * MASK_RANGE)), so the material can lay its bands - paving, trodden dirt, a
	// soil margin, the grass's lip - at real widths (ground grill, 2026-12-14)
	const int32 W = FMath::RoundToInt(Paths::MASK_W * Paths::PX_PER_M), H = FMath::RoundToInt(Paths::MASK_H * Paths::PX_PER_M);
	// sRGB colour, like the material's placeholder (Black): stored sRGB-encoded so the shader reads the field itself
	UTexture2D* Tex = UTexture2D::CreateTransient(W, H, PF_B8G8R8A8, TEXT("T_PathMask"));
	if (!Tex || !GroundMat)
	{
		return;
	}
	Tex->SRGB = true;
	Tex->Filter = TF_Bilinear;
	Tex->AddressX = TA_Clamp;
	Tex->AddressY = TA_Clamp;
	FTexture2DMipMap& Mip = Tex->GetPlatformData()->Mips[0];
	FColor* Px = static_cast<FColor*>(Mip.BulkData.Lock(LOCK_READ_WRITE));
	for (int32 J = 0; J < H; ++J)
	{
		for (int32 I = 0; I < W; ++I)
		{
			const float X = Paths::MASK_X0 + (I + 0.5f) / Paths::PX_PER_M, Z = Paths::MASK_Z0 + (J + 0.5f) / Paths::PX_PER_M;
			auto Enc = [](float D) { return FMath::Clamp(0.5f + D / (2.0f * Paths::MASK_RANGE), 0.0f, 1.0f); };
			Px[J * W + I] = FLinearColor(Enc(Paths::Dist(X, Z)), Enc(Paths::PavedDist(X, Z)), 0.0f, 1.0f).ToFColor(true);
		}
	}
	Mip.BulkData.Unlock();
	Tex->UpdateResource();
	PathMask = Tex;
	GroundMat->SetTextureParameterValue(TEXT("TPath"), Tex);
	GroundMat->SetScalarParameterValue(TEXT("PathX0"), Paths::MASK_X0);
	GroundMat->SetScalarParameterValue(TEXT("PathZ0"), Paths::MASK_Z0);
	GroundMat->SetScalarParameterValue(TEXT("PathW"), Paths::MASK_W);
	GroundMat->SetScalarParameterValue(TEXT("PathH"), Paths::MASK_H);
	GroundMat->SetScalarParameterValue(TEXT("MaskRange"), Paths::MASK_RANGE);
	GroundMat->SetScalarParameterValue(TEXT("GrassEdge"), Paths::GRASS_EDGE);
}

void ABakunawaGame::BuildWorld()
{
	MatWood = Shapes::Lit(this, FLinearColor(0.36f, 0.30f, 0.24f));
	// painted ground (M_VillageGround: sand on the shore, grass inland, paved and dirt paths; world-aligned)
	GroundMat = UMaterialInstanceDynamic::Create(Shapes::Load(TEXT("/Game/Bakunawa/Materials/M_VillageGround.M_VillageGround")), this);
	BakePathMask();
	// land (top at y=0, from the shore z=0 back to z=36)
	Shapes::Box(this, nullptr, FVector(84, 4, 36), FVector(0, -2, 18), GroundMat, true);
	BuildLand();
	BuildHills();
	BuildBank();
	SeaMat = UMaterialInstanceDynamic::Create(Shapes::Load(TEXT("/Game/Bakunawa/Materials/M_Sea.M_Sea")), this);
	MakeSea()->SetMaterial(0, SeaMat);
	BuildSeabed();
	// docks: the walkway + platform boxes stay as their collision, hidden; the pack's bridge pieces, plank decks and
	// posts dress them (DockLayout)
	PlankMat = UMaterialInstanceDynamic::Create(Shapes::Load(TEXT("/Game/Bakunawa/Materials/M_Planks.M_Planks")), this);
	UInstancedStaticMeshComponent* DockIsm[DockLayout::Count] = {};
	const TCHAR* DockMesh[DockLayout::Count] = { Look::DockBridge, Look::DockDeck, Look::DockPiling, Look::DockMooring };
	for (int32 K = 0; K < DockLayout::Count; ++K)
	{
		if (UStaticMesh* Mesh = Look::Get<UStaticMesh>(DockMesh[K]))
		{
			DockIsm[K] = AddInstanced(Mesh);
		}
	}
	for (float X : Tune::DOCK_XS)
	{
		FVector WalkC, WalkS;
		VillageGeo::DockWalkway(X, WalkC, WalkS);
		const bool bDressed = DockIsm[DockLayout::Bridge] && DockIsm[DockLayout::Deck];
		for (UStaticMeshComponent* C : { Shapes::Box(this, nullptr, WalkS, WalkC, PlankMat, true),
			Shapes::Box(this, nullptr, FVector(10.0, 0.4, 8.0), FVector(X, -0.2, -15.5), PlankMat, true) })
		{
			C->SetHiddenInGame(bDressed);   // fall back to the plain plank boxes if the pack is missing
			C->SetCastShadow(!bDressed);
		}
		for (const DockLayout::FPiece& P : DockLayout::Pieces(X))
		{
			if (DockIsm[P.Kind])
			{
				DockIsm[P.Kind]->AddInstance(FTransform(FRotator(0.0f, P.YawDeg, 0.0f), G2U(P.PosG), P.Scale), true);
			}
		}
	}
	BuildShore();
	BuildDressing();
	BuildAnimGallery();
	BuildMeshGallery();
	// village drum (the user's Tripo drum) + drummer (the beat comes from here)
	if (UStaticMesh* Drum = Look::Get<UStaticMesh>(Look::Drum))
	{
		DrumMesh = Shapes::AddMesh(this, nullptr, Drum, G2U(Look::DRUM_POS), FVector(Look::DRUM_TALL), FRotator::ZeroRotator, nullptr);
	}
	// Lolo the drummer: a grown-up mannequin behind the drum, facing it and the sea; OnBeat plays the punch
	Drummer = NewObject<USkeletalMeshComponent>(this);
	Drummer->SetupAttachment(RootComponent);
	Mannequin::Dress(Drummer, false, 1.75f);
	Drummer->RegisterComponent();
	AddInstanceComponent(Drummer);
	Drummer->SetWorldLocation(G2U(Look::DRUM_POS + FVector(0, 0, Look::LOLO_FROM_DRUM)));   // his palms come down on the drum's head
	Mannequin::Tint(Drummer, this, FLinearColor(0.55f, 0.5f, 0.45f));
	Drummer->SetAnimInstanceClass(UKidAnim::StaticClass());
	if (UKidAnim* A = Cast<UKidAnim>(Drummer->GetAnimInstance()))
	{
		FAnimDrive D;
		D.Hold = EAnimHold::Drum;
		A->SetDrive(D);
	}
	AddLabel(TEXT("LOLO'S DRUM"), FVector(0, 2.15, 9.5), FLinearColor(1, 0.85f, 0.6f), 56, false, ELabelStyle::Place);
	// a warm lamp by the drum that pulses on every beat
	DrumLight = AddComp<UPointLightComponent>(this, G2U(FVector(0, 3.2, 10.2)));
	DrumLight->SetIntensityUnits(ELightUnits::Candelas);   // runtime-made lights default to unitless
	DrumLight->SetLightColor(FLinearColor(1.0f, 0.62f, 0.3f));
	DrumLight->SetAttenuationRadius(900.0f);
	DrumLight->SetCastShadows(false);
	DrumLight->SetVolumetricScatteringIntensity(3.0f);
}

UInstancedStaticMeshComponent* ABakunawaGame::AddInstanced(UStaticMesh* Mesh)
{
	UInstancedStaticMeshComponent* C = AddComp<UInstancedStaticMeshComponent>(this);
	C->SetStaticMesh(Mesh);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetCanEverAffectNavigation(false);
	return C;
}

void ABakunawaGame::BuildLand()
{
	// The coast goes on past the village (the old land ended in a cliff on three sides): same material, same height,
	// solid. Three boxes around the play area so no top faces overlap (no z-fighting).
	Shapes::Box(this, nullptr, FVector(158, 4, 200), FVector(-121, -2, 100), GroundMat, true);
	Shapes::Box(this, nullptr, FVector(158, 4, 200), FVector(121, -2, 100), GroundMat, true);
	Shapes::Box(this, nullptr, FVector(84, 4, 164), FVector(0, -2, 118), GroundMat, true);
	// ...but you stay in the village: invisible walls like the house blockers (ECC_Destructible: they stop you,
	// bots walk through), from just inside the sea to the back. The camera ignores them.
	const FVector Walls[3][2] = {
		{ FVector(0.4, 6.0, 38.5), FVector(-42.5, 3.0, 18.25) },
		{ FVector(0.4, 6.0, 38.5), FVector(42.5, 3.0, 18.25) },
		{ FVector(85.4, 6.0, 0.4), FVector(0, 3.0, 36.5) } };
	for (const auto& W : Walls)
	{
		UStaticMeshComponent* C = Shapes::Box(this, nullptr, W[0], W[1], nullptr, true);
		C->SetCollisionObjectType(ECC_Destructible);
		C->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
		C->SetHiddenInGame(true);
		C->SetCastShadow(false);
	}
}

void ABakunawaGame::BuildSeabed()
{
	// Look pass 4: the sea is clear now, so it needs a floor: the bank's pebbly sand (GroundMat paints it, being below
	// the land's top) from just under the bank's last point (-2.74 m) out and down into the deep, where absorption
	// turns it blue-green. No collision (swimming is not physics), no shadow.
	constexpr float X_HALF = 220.0f, Z_FAR = -420.0f, STEP = 4.0f;
	auto Y = [](float Z) { return -2.8f - FMath::Max(0.0f, -6.0f - Z) * 0.1f; };   // -2.8 to z -6, then 1 in 10 down
	const int32 Cols = FMath::RoundToInt(2.0f * X_HALF / STEP) + 1;
	const int32 Rows = FMath::RoundToInt(-Z_FAR / STEP) + 1;
	TArray<FVector> V;
	TArray<FVector> Nrm;
	TArray<int32> Tri;
	for (int32 J = 0; J < Rows; ++J)
	{
		const float Z = -J * STEP;   // 0 (under the bank) out to sea
		const FVector N = FVector(Y(Z + 0.5f) - Y(Z - 0.5f), 0.0f, 1.0f).GetSafeNormal();   // leans out to sea (+X) where it drops
		for (int32 I = 0; I < Cols; ++I)
		{
			V.Add(G2U(FVector(-X_HALF + I * STEP, Y(Z), Z)));
			Nrm.Add(N);
		}
	}
	for (int32 J = 0; J + 1 < Rows; ++J)
	{
		for (int32 I = 0; I + 1 < Cols; ++I)
		{
			// rows run toward -Z (Unreal +X): the reverse of the hills' rows, so the winding flips to keep facing up
			const int32 A = J * Cols + I, B = A + 1, C = A + Cols, D = C + 1;
			Tri.Append({ A, B, C, B, D, C });
		}
	}
	UProceduralMeshComponent* Mesh = AddComp<UProceduralMeshComponent>(this);
	Mesh->CreateMeshSection_LinearColor(0, V, Tri, Nrm, {}, {}, {}, false);
	Mesh->SetMaterial(0, GroundMat);
	Mesh->SetCastShadow(false);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ABakunawaGame::BuildHills()
{
	// One mesh over the Hills grid (Hills.h); Hills::Height keeps it far under the land and the seabed near the
	// village, so only the far hills show. No collision, no shadow (a low sun would darken the village), plain green:
	// the fog does the rest (soft blue-grey shapes, as in the reference).
	const int32 Cols = FMath::RoundToInt(2.0f * Hills::X_HALF / Hills::STEP) + 1;
	const int32 Rows = FMath::RoundToInt((Hills::Z_MAX - Hills::Z_MIN) / Hills::STEP) + 1;
	TArray<FVector> V;
	TArray<FVector> Nrm;
	TArray<int32> Tri;
	V.Reserve(Cols * Rows);
	Nrm.Reserve(Cols * Rows);
	for (int32 J = 0; J < Rows; ++J)
	{
		const float Z = Hills::Z_MIN + J * Hills::STEP;
		for (int32 I = 0; I < Cols; ++I)
		{
			const float X = -Hills::X_HALF + I * Hills::STEP;
			V.Add(G2U(FVector(X, Hills::Height(X, Z), Z)));
			const float Dx = (Hills::Height(X + 1.0f, Z) - Hills::Height(X - 1.0f, Z)) * 0.5f;
			const float Dz = (Hills::Height(X, Z + 1.0f) - Hills::Height(X, Z - 1.0f)) * 0.5f;
			Nrm.Add(FVector(Dz, -Dx, 1.0f).GetSafeNormal());   // Godot (-dH/dx, 1, -dH/dz) in Unreal axes
		}
	}
	for (int32 J = 0; J + 1 < Rows; ++J)
	{
		for (int32 I = 0; I + 1 < Cols; ++I)
		{
			const int32 A = J * Cols + I, B = A + 1, C = A + Cols, D = C + 1;
			Tri.Append({ A, C, B, B, C, D });   // facing up (same winding as the bank)
		}
	}
	UProceduralMeshComponent* Mesh = AddComp<UProceduralMeshComponent>(this);
	Mesh->CreateMeshSection_LinearColor(0, V, Tri, Nrm, {}, {}, {}, false);
	Mesh->SetMaterial(0, Shapes::Lit(this, FLinearColor(0.07f, 0.16f, 0.08f), 1.0f));
	Mesh->SetCastShadow(false);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ABakunawaGame::BuildBank()
{
	// The sand bank (Shore.h) from the land's top edge into the sea, so the land's vertical face never shows. Section 0
	// is the dry part: solid (swimmers can't swim into sand; Shore::SetupBankCollision: the lip is ground, the slope
	// slides a kid into the water as they fell in before). Section 1 is under water, no collision.
	constexpr float X0 = -200.0f, X1 = 200.0f, Step = 0.5f;
	const int32 Cols = FMath::RoundToInt((X1 - X0) / Step) + 1;
	UProceduralMeshComponent* Bank = AddComp<UProceduralMeshComponent>(this);
	TArray<FVector2D> P;
	for (int32 Sec = 0; Sec < 2; ++Sec)
	{
		const int32 From = Sec == 0 ? 0 : Shore::DryPoints - 1;
		TArray<FVector> V, Nrm;
		TArray<int32> Tri;
		int32 Rows = 0;
		for (int32 C = 0; C < Cols; ++C)
		{
			const float X = X0 + C * Step;
			Shore::BankProfile(X, P);
			const int32 To = Sec == 0 ? Shore::DryPoints - 1 : P.Num() - 1;
			Rows = To - From + 1;
			for (int32 I = From; I <= To; ++I)
			{
				const FVector2D D = P[FMath::Min(I + 1, P.Num() - 1)] - P[FMath::Max(I - 1, 0)];
				const FVector2D N = FVector2D(D.Y, -D.X).GetSafeNormal();   // (z, y): out to sea and up
				V.Add(G2U(FVector(X, P[I].Y, P[I].X)));
				Nrm.Add(FVector(-N.X, 0.0, N.Y));
			}
		}
		for (int32 C = 0; C + 1 < Cols; ++C)
		{
			for (int32 R = 0; R + 1 < Rows; ++R)
			{
				const int32 A = C * Rows + R, B = A + 1, Cc = A + Rows, Dd = Cc + 1;
				Tri.Append({ A, Cc, B, B, Cc, Dd });   // facing out to sea and up
			}
		}
		Bank->CreateMeshSection_LinearColor(Sec, V, Tri, Nrm, {}, {}, {}, Sec == 0);
		Bank->SetMaterial(Sec, GroundMat);
	}
	Shore::SetupBankCollision(Bank);
	Bank->SetCastShadow(false);
	Bank->SetCanEverAffectNavigation(false);
}

void ABakunawaGame::BuildShore()
{
	// rocks on the sand bank around the waterline (Shore::Rocks): bedded in the sand, none in front of the docks
	UStaticMesh* Meshes[] = { Look::Get<UStaticMesh>(Look::Rock1), Look::Get<UStaticMesh>(Look::Rock2),
		Look::Get<UStaticMesh>(Look::Rock3), Look::Get<UStaticMesh>(Look::Rock4) };
	constexpr int32 N = UE_ARRAY_COUNT(Meshes);
	UInstancedStaticMeshComponent* Ism[N] = {};
	for (int32 I = 0; I < N; ++I)
	{
		Ism[I] = Meshes[I] ? AddInstanced(Meshes[I]) : nullptr;
	}
	FRandomStream Tilt(911);
	for (const Shore::FRock& Rk : Shore::Rocks(N))
	{
		if (!Ism[Rk.Kind])
		{
			continue;
		}
		const FBoxSphereBounds B = Meshes[Rk.Kind]->GetBounds();
		const float S = Rk.SizeM * 100.0f / FMath::Max(1.0f, 2.0f * float(FMath::Max(B.BoxExtent.X, B.BoxExtent.Y)));
		const FVector Scale(S, S, S * Tilt.FRandRange(0.6f, 0.95f));
		const FVector P = G2U(Rk.PosG);
		const float Z = P.Z - float(B.Origin.Z - B.BoxExtent.Z) * Scale.Z;
		Ism[Rk.Kind]->AddInstance(FTransform(FRotator(Tilt.FRandRange(-8.0f, 8.0f), Rk.YawDeg, Tilt.FRandRange(-8.0f, 8.0f)),
			FVector(P.X, P.Y, Z), Scale), true);
	}

	// the pebble shore (look pass 4, Shore::Pebbles): StyleHex stones along the waterline and in the clear shallows
	UStaticMesh* Stones[Shore::PEBBLE_KINDS] = { Look::Get<UStaticMesh>(Look::Stone1), Look::Get<UStaticMesh>(Look::Stone2),
		Look::Get<UStaticMesh>(Look::Stone3), Look::Get<UStaticMesh>(Look::Boulder) };
	TArray<FTransform> Xf[Shore::PEBBLE_KINDS];
	for (const Shore::FPebble& Pb : Shore::Pebbles())
	{
		UStaticMesh* M = Stones[Pb.Kind];
		if (!M)
		{
			continue;
		}
		const FBoxSphereBounds B = M->GetBounds();
		const float S = Pb.Size * 100.0f / FMath::Max(1.0f, 2.0f * float(FMath::Max(B.BoxExtent.X, B.BoxExtent.Y)));
		const FVector Scale(S, S, S * Tilt.FRandRange(0.55f, 0.9f));   // flattish, like river stones
		const FVector P = G2U(Pb.PosG);
		const float Z = P.Z - float(B.Origin.Z - B.BoxExtent.Z) * Scale.Z;
		Xf[Pb.Kind].Add(FTransform(FRotator(Tilt.FRandRange(-10.0f, 10.0f), Pb.YawDeg, Tilt.FRandRange(-10.0f, 10.0f)), FVector(P.X, P.Y, Z), Scale));
	}
	for (int32 K = 0; K < Shore::PEBBLE_KINDS; ++K)
	{
		if (Stones[K] && Xf[K].Num() > 0)
		{
			UInstancedStaticMeshComponent* C = AddInstanced(Stones[K]);
			C->SetCastShadow(K == 3);   // only the boulders: hundreds of tiny shadows cost more than they show
			C->AddInstances(Xf[K], false, true);
		}
	}
}

namespace
{
	// Look pass 5: one family of greens (the user's reference picture): grass blades rise from the painted ground's
	// green (M_VillageGround: T_Grass x GrassTint x Bright) to a lighter yellow-green at their tips; the bushes and the
	// green trees take the same hues, darker low down and lighter where the light hits. Linear colours.
	struct FLeafColour { FLinearColor Base, Top, Sss; };
	// (ground grill: the painted ground grew lighter - working sky light, dry and worn stretches - and the clumps, far
	// off all base colour, stood out as dark smudges along every path, sootiest at dusk: base x1.45, a little less
	// saturated, tips x1.2)
	const FLeafColour GRASS = { FLinearColor(0.125f, 0.26f, 0.058f), FLinearColor(0.28f, 0.5f, 0.1f), FLinearColor() };
	const FLeafColour BUSH = { FLinearColor(0.06f, 0.14f, 0.028f), FLinearColor(0.22f, 0.42f, 0.065f), FLinearColor(0.07f, 0.12f, 0.018f) };
	// tree leaves by Dressing tint: green (look pass 5), then look pass 4's groves: red, pink blossom, autumn gold
	const FLeafColour LEAVES[Dressing::TINT_COUNT] = {
		{ FLinearColor(0.045f, 0.11f, 0.03f), FLinearColor(0.22f, 0.42f, 0.07f), FLinearColor(0.07f, 0.12f, 0.02f) },
		{ FLinearColor(0.20f, 0.015f, 0.01f), FLinearColor(0.80f, 0.09f, 0.03f), FLinearColor(0.35f, 0.03f, 0.01f) },
		{ FLinearColor(0.40f, 0.13f, 0.24f), FLinearColor(0.95f, 0.50f, 0.68f), FLinearColor(0.50f, 0.18f, 0.30f) },
		{ FLinearColor(0.28f, 0.11f, 0.01f), FLinearColor(0.90f, 0.52f, 0.04f), FLinearColor(0.35f, 0.16f, 0.02f) } };
}

void ABakunawaGame::BuildDressing()
{
	UStaticMesh* Meshes[Dressing::Count] = {};
	TArray<FTransform> Xf[Dressing::Count][Dressing::TINT_COUNT];   // per kind and leaf colour (only trees get a tint)
	for (const Dressing::FDressItem& It : Dressing::Layout())
	{
		const Dressing::FKindInfo& K = Dressing::Info(It.Kind);
		if (!Meshes[It.Kind])
		{
			Meshes[It.Kind] = Look::Get<UStaticMesh>(K.Path);
			if (!Meshes[It.Kind])
			{
				continue;
			}
		}
		// scale the mesh to the kind's size in metres (packs are authored at different scales); bottom on the ground,
		// except the carpet, which sits on its pivot (the flower heads are modelled 18-32 cm up, above the grass)
		const FBoxSphereBounds B = Meshes[It.Kind]->GetBounds();
		const float Ref = K.bByHeight ? 2.0f * float(B.BoxExtent.Z) : 2.0f * float(FMath::Max(B.BoxExtent.X, B.BoxExtent.Y));
		const float S = K.SizeM * It.Scale * 100.0f / FMath::Max(1.0f, Ref);
		FVector P = G2U(It.PosG);
		if (!K.bDense)
		{
			P.Z -= float(B.Origin.Z - B.BoxExtent.Z) * S;
		}
		Xf[It.Kind][FMath::Clamp(It.Tint, 0, Dressing::TINT_COUNT - 1)].Add(FTransform(FRotator(0, It.YawDeg, 0), P, FVector(S)));
	}
	// the StyleHex foliage materials, recoloured once each (Palette above): the grass on MI_Grass (Tools/make_assets.py:
	// the pack's grass with its terrain-colour switch off), bushes and tree leaves on tinted copies of their own
	UMaterialInterface* GrassMI = Shapes::Load(TEXT("/Game/Bakunawa/Materials/MI_Grass.MI_Grass"));
	TMap<TPair<UMaterialInterface*, int32>, UMaterialInstanceDynamic*> Recoloured;
	auto Recolour = [this, GrassMI, &Recoloured](UMaterialInterface* Src, int32 Tint) -> UMaterialInterface*
	{
		const FString Name = Src ? Src->GetName() : FString();
		const bool bGrass = Name == TEXT("MI_Fol_Grass_Atlas");
		const bool bBush = Name == TEXT("MI_Fol_Bushes");
		const bool bLeaves = Name.StartsWith(TEXT("MI_Tree_Leaves"));
		if (!bGrass && !bBush && !bLeaves)
		{
			return nullptr;   // trunks, flowers, stones: as the pack made them
		}
		const TPair<UMaterialInterface*, int32> Key(Src, Tint);
		if (UMaterialInstanceDynamic* const* Hit = Recoloured.Find(Key))
		{
			return *Hit;
		}
		UMaterialInstanceDynamic* M = nullptr;
		if (bGrass)
		{
			if (GrassMI)
			{
				M = UMaterialInstanceDynamic::Create(GrassMI, this);
				M->SetVectorParameterValue(TEXT("Base Color"), GRASS.Base);
				M->SetVectorParameterValue(TEXT("Top Color"), GRASS.Top);
			}
		}
		else
		{
			const FLeafColour& L = bBush ? BUSH : LEAVES[FMath::Clamp(Tint, 0, Dressing::TINT_COUNT - 1)];
			M = UMaterialInstanceDynamic::Create(Src, this);
			M->SetVectorParameterValue(TEXT("Color Base"), L.Base);
			M->SetVectorParameterValue(TEXT("Color Top"), L.Top);
			M->SetVectorParameterValue(TEXT("Subsurface Color"), L.Sss);
		}
		Recoloured.Add(Key, M);
		return M;
	};
	for (int32 Kind = 0; Kind < Dressing::Count; ++Kind)
	for (int32 Tint = 0; Tint < Dressing::TINT_COUNT; ++Tint)
	{
		if (!Meshes[Kind] || Xf[Kind][Tint].IsEmpty())
		{
			continue;
		}
		const Dressing::FKindInfo& K = Dressing::Info(Kind);
		UInstancedStaticMeshComponent* C = nullptr;
		if (K.bDense)
		{
			// thousands of clumps: a culling tree, no shadows, faded out past 45-65 m
			UHierarchicalInstancedStaticMeshComponent* H = AddComp<UHierarchicalInstancedStaticMeshComponent>(this);
			H->SetStaticMesh(Meshes[Kind]);
			H->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			H->SetCanEverAffectNavigation(false);
			H->SetCullDistances(4500, 6500);
			C = H;
		}
		else
		{
			C = AddInstanced(Meshes[Kind]);
		}
		C->SetCastShadow(K.bShadow);
		if (Dressing::IsPlant(Kind))
		{
			for (int32 Slot = 0; Slot < Meshes[Kind]->GetStaticMaterials().Num(); ++Slot)
			{
				if (UMaterialInterface* M = Recolour(Meshes[Kind]->GetMaterial(Slot), Tint))
				{
					C->SetMaterial(Slot, M);
				}
			}
		}
		C->AddInstances(Xf[Kind][Tint], false, true);
	}
}

void ABakunawaGame::BuildMoon()
{
	MoonMat = UMaterialInstanceDynamic::Create(Shapes::Load(TEXT("/Game/Bakunawa/Materials/M_Moon.M_Moon")), this);
	MoonMat->SetScalarParameterValue(TEXT("Radius"), Tune::MOON_R * 100.0f);
	Moon = Shapes::AddMesh(this, nullptr, Shapes::SphereMesh(), G2U(Tune::MOON_POS), FVector(2.0f * Tune::MOON_R),
		FRotator::ZeroRotator, MoonMat);
	NoLumenCard(Moon);
	Moon->SetCastShadow(false);   // a sky object: its shadow drew a hard beam through the dusk fog
}

void ABakunawaGame::BuildBell()
{
	Bell.Pos = Tune::BELL_POS;
	Bell.Root = NewObject<USceneComponent>(this);
	Bell.Root->SetupAttachment(RootComponent);
	Bell.Root->SetRelativeLocation(G2U(Tune::BELL_POS));
	Bell.Root->RegisterComponent();
	AddInstanceComponent(Bell.Root);
	// the user's Tripo bamboo frame, its face to the play camera (which looks out to sea): yaw 90 lays its wide side
	// (local X) along the beach; the Tripo bell hangs from its beam on a pivot at the hook and rocks about the beam
	// (UpdateLook)
	if (UStaticMesh* Frame = Look::Get<UStaticMesh>(Look::BellFrame))
	{
		Shapes::AddMesh(this, Bell.Root, Frame, FVector::ZeroVector, FVector(Look::BELL_FRAME_TALL), FRotator(0, 90, 0), nullptr);
	}
	Bell.Swing = NewObject<USceneComponent>(this);
	Bell.Swing->SetupAttachment(Bell.Root);
	Bell.Swing->SetRelativeLocation(FVector(0, 0, Look::BELL_HOOK_Y * 100.0f));
	Bell.Swing->RegisterComponent();
	AddInstanceComponent(Bell.Swing);
	if (UStaticMesh* BellMesh = Look::Get<UStaticMesh>(Look::Bell))
	{
		Shapes::AddMesh(this, Bell.Swing, BellMesh, FVector(0, 0, -Look::BELL_TALL * 100.0f), FVector(Look::BELL_TALL), FRotator::ZeroRotator, nullptr);
	}
	// the bell's reach: a thin gold ring with a faint glow inside
	{
		Shapes::FRing R;
		R.Color = FLinearColor(1.0f, 0.8f, 0.4f);
		R.Radius = 2.6f;
		R.Width = 0.07f;
		R.Alpha = 0.7f;
		R.Halo = 0.1f;
		UMaterialInstanceDynamic* M = Shapes::RingMat(this, R);
		GroundRings.Add(M);
		Shapes::RingDisc(this, Bell.Root, FVector(0, 0.03, 0), R.Radius, M);
		BellRingMat = M;
	}
	// the guidance's "go to the bell": a warm light over the bell fades in (UpdateGuide)
	BellGlow = NewObject<UPointLightComponent>(this);
	BellGlow->SetupAttachment(Bell.Root);
	BellGlow->SetRelativeLocation(FVector(0, 0, 260.0f));
	BellGlow->SetLightColor(FLinearColor(1.0f, 0.72f, 0.35f));
	BellGlow->SetAttenuationRadius(600.0f);
	BellGlow->SetIntensity(0.0f);
	BellGlow->SetCastShadows(false);
	BellGlow->RegisterComponent();
	AddInstanceComponent(BellGlow);
	AddLabel(TEXT("BELL"), Tune::BELL_POS + FVector(0, Look::BELL_FRAME_TALL + 0.35f, 0), FLinearColor(1, 0.85f, 0.5f), 44, false, ELabelStyle::Place);
}

Shapes::FRing ABakunawaGame::DoorRing(bool bStirring) const
{
	Shapes::FRing R;
	// a ring of small warm-gold dots turning slowly, a faint glow inside it (the area a bang reaches)
	R.Color = bStirring ? FLinearColor(1.0f, 0.5f, 0.18f) : FLinearColor(1.0f, 0.78f, 0.38f);
	R.Radius = Tune::WAKE_R;
	R.Width = 0.13f;
	R.Dashes = 30.0f;
	R.DashFill = 0.0f;   // round dots
	R.Spin = 0.012f;
	R.Halo = bStirring ? 0.2f : 0.12f;
	R.Alpha = 0.9f;
	R.Glow = GroundGlow;
	return R;
}

int32 ABakunawaGame::AddLabel(const FString& Text, const FVector& PosG, const FLinearColor& Col, float Size, bool bThrough, ELabelStyle Style)
{
	FWorldLabel L;
	L.Style = Style;
	L.Text = Text;
	L.PosG = PosG;
	L.Color = Col;
	L.Size = Size;
	L.bThrough = bThrough;
	return Labels.Add(L);
}

void ABakunawaGame::BuildHouses()
{
	// the user's Tripo bahay kubo, ladders to the sea (HouseKit.h measured and fitted them).
	UStaticMesh* PostMesh = Look::Get<UStaticMesh>(Look::Lamppost);
	constexpr float LANTERN_H = 2.4f;                 // door lantern post height (the pack lamppost is 5.12 m)
	constexpr float LANTERN_HEAD = 0.93f * LANTERN_H;  // the lamp box near the top of the post
	for (int32 Si = 0; Si < UE_ARRAY_COUNT(Tune::HOUSE_SPOTS); ++Si)
	{
		const HouseKit::FPlaced P = HouseKit::Place(Si);
		const HouseKit::FModel& M = HouseKit::Model(P.Model);
		if (UStaticMesh* Mesh = Look::Get<UStaticMesh>(M.Path))
		{
			Shapes::AddMesh(this, nullptr, Mesh, G2U(P.Centre + M.PivotG), FVector(M.Scale), FRotator(0, M.YawDeg, 0), nullptr);   // no collision
		}
		// invisible blocker up to the eaves: stops you (and the camera), bots walk through (ECC_Destructible)
		const float WallH = M.Height * 0.6f;
		UStaticMeshComponent* Hc = Shapes::Box(this, nullptr, FVector(P.Half.X * 2.0, WallH, P.Half.Y * 2.0), P.Centre + FVector(0, WallH * 0.5f, 0), nullptr, true);
		Hc->SetCollisionObjectType(ECC_Destructible);
		Hc->SetHiddenInGame(true);
		Hc->SetCastShadow(false);
		// door lantern: a pack lamppost with a glass ball that lights up when the house wakes
		FHouse H;
		H.Id = Houses.Num();
		const FVector Lantern = HouseKit::LanternAt(Si);
		if (PostMesh)
		{
			Shapes::AddMesh(this, nullptr, PostMesh, G2U(Lantern), FVector(LANTERN_H / 5.12f), FRotator(0, M.YawDeg, 0), nullptr);
		}
		H.Win = Shapes::Lit(this, FLinearColor(0.05f, 0.05f, 0.06f), 0.6f);
		UStaticMeshComponent* Glass = Shapes::Ball(this, nullptr, 0.11f, Lantern + FVector(0, LANTERN_HEAD, 0), H.Win);
		Glass->SetCastShadow(false);
		H.WinLight = AddComp<UPointLightComponent>(this, G2U(Lantern + FVector(0, LANTERN_HEAD, -0.6)));   // a little out front: spills on the door and the ground
		H.WinLight->SetIntensityUnits(ELightUnits::Candelas);   // runtime-made lights default to unitless
		H.WinLight->SetLightColor(FLinearColor(1.0f, 0.7f, 0.35f));
		H.WinLight->SetAttenuationRadius(800.0f);
		H.WinLight->SetCastShadows(false);
		H.WinLight->SetVolumetricScatteringIntensity(3.0f);   // a warm haze in the fog
		H.WinLight->SetVisibility(false);
		H.Pos = FVector(Tune::HOUSE_SPOTS[Si].X, 0, Tune::HOUSE_SPOTS[Si].Y);   // gameplay spot (bell reach)
		H.Door = P.Door;
		H.Need = Tune::WAKE_NEED;
		// where to bang: a ring of soft warm dashes on the ground, turning slowly (M_GroundRing; the grey chalk dashes
		// were "2d lines" to the user, and a filled disc read as a dark hole in daylight)
		H.MarkMat = Shapes::RingMat(this, DoorRing(false));
		GroundRings.Add(H.MarkMat);
		H.Mark = Shapes::RingDisc(this, nullptr, FVector(H.Door.X, 0.03, H.Door.Z), Tune::WAKE_R, H.MarkMat);
		H.Zzz = AddLabel(TEXT("Zzz"), FVector(P.Centre.X, M.Height + 0.5f, P.Centre.Z), FLinearColor(0.75f, 0.85f, 1.0f), 110, true, ELabelStyle::Sleep);
		const int32 Hi = Houses.Add(H);
		for (int32 I = 0; I < 2; ++I)
		{
			MakeVillager(Hi, I);
		}
		HouseLabel(Houses[Hi]);
	}
}

void ABakunawaGame::MakeVillager(int32 HouseIdx, int32 I)
{
	FHouse& H = Houses[HouseIdx];
	FVillager V;
	V.House = HouseIdx;
	V.Tall = I == 0 ? 1.5f : 1.15f;
	V.Node = NewObject<USceneComponent>(this);
	V.Node->SetupAttachment(RootComponent);
	V.Node->RegisterComponent();
	AddInstanceComponent(V.Node);
	const FLinearColor C = I == 0 ? FLinearColor(0.62f, 0.55f, 0.45f) : FLinearColor(0.5f, 0.6f, 0.55f);
	// UE mannequin: grown-up and child of each house, Manny / Quinn alternating between houses
	V.Skel = NewObject<USkeletalMeshComponent>(this);
	V.Skel->SetupAttachment(V.Node);
	Mannequin::Dress(V.Skel, (HouseIdx + I) % 2 == 1, I == 0 ? 1.8f : 1.3f);   // grown-up / child (V.Tall keeps the spike's label heights)
	V.Skel->RegisterComponent();
	AddInstanceComponent(V.Skel);
	V.Skel->SetAnimInstanceClass(UKidAnim::StaticClass());
	Mannequin::Tint(V.Skel, this, C);
	KidPose::AddProps(V.Skel, V.Pot, V.Spoon);
	V.Pos = H.Door;
	V.Node->SetWorldLocation(G2U(V.Pos));
	V.Node->SetVisibility(false, true);
	V.Mark = AddLabel(TEXT("!"), FVector(0, V.Tall + 0.6f, 0), FLinearColor(1.0f, 0.45f, 0.3f), 96, false, ELabelStyle::Alert);
	Labels[V.Mark].Follow = V.Node;
	Labels[V.Mark].bVisible = false;
	const int32 Vi = Villagers.Add(V);
	H.Fam.Add(Vi);
}

void ABakunawaGame::BuildTorches()
{
	UNiagaraSystem* Fire = Look::Get<UNiagaraSystem>(Look::FxTorch);
	for (const FVector& Tp : Tune::TORCH_SPOTS)
	{
		// the post casts no shadow: its own torch, 0.3 m above its top, drew a dark disc round its foot at night
		Shapes::Cyl(this, nullptr, 0.08f, 0.1f, 2.2f, Tp + FVector(0, 1.1, 0), MatWood)->SetCastShadow(false);
		FTorch T;
		T.Pos = Tp;
		T.Flame = NewObject<UNiagaraComponent>(this);
		T.Flame->SetupAttachment(RootComponent);
		T.Flame->SetAsset(Fire);
		T.Flame->SetRelativeLocation(G2U(Tp + FVector(0, Look::TORCH_FIRE_Y, 0)));
		T.Flame->SetRelativeScale3D(FVector(Look::TORCH_FIRE_SCALE));
		T.Flame->SetCastShadow(false);
		T.Flame->RegisterComponent();
		AddInstanceComponent(T.Flame);
		T.Flame->Activate(true);
		T.Light = AddComp<UPointLightComponent>(this, G2U(Tp + FVector(0, 2.5, 0)));
		T.Light->SetIntensityUnits(ELightUnits::Candelas);   // runtime-made lights default to unitless
		T.Light->SetLightColor(FLinearColor(1.0f, 0.62f, 0.3f));
		T.Light->SetAttenuationRadius(Tune::TORCH_LIGHT_R * 100.0f);
		T.Light->SetSourceRadius(15.0f);
		T.Light->SetCastShadows(true);
		T.Light->SetVolumetricScatteringIntensity(4.0f);   // a warm halo in the fog
		T.Light->bCastVolumetricShadow = false;            // (cheap halos: no shadowed fog per torch)
		T.Mark = AddLabel(TEXT("TORCH OUT"), Tp + FVector(0, 3.3, 0), FLinearColor(1.0f, 0.4f, 0.3f), 54, true, ELabelStyle::Alert);
		Labels[T.Mark].bVisible = false;
		Torches.Add(T);
	}
}

void ABakunawaGame::BuildSpots()
{
	// where awake families stand and bang: the two shore rows, plus clusters round the bell plaza and the inland
	// torches (the night village, 2026-12-15: they drift between them)
	for (const FVector& P : Village::StandSpots())
	{
		Spots.Add({ P, false });
	}
}

void ABakunawaGame::LoadSounds()
{
	auto L = [](const TCHAR* Name) { return LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Bakunawa/Audio/%s.%s"), Name, Name)); };
	SDrum = L(TEXT("S_Drum"));
	SPot = L(TEXT("S_Pot"));
	SBell = L(TEXT("S_Bell"));
	SRoar = L(TEXT("S_Roar"));
	SSplash = L(TEXT("S_Splash"));
	SMortar = L(TEXT("S_Mortar"));
	SGong = L(TEXT("S_Gong"));
}

void ABakunawaGame::SpawnKids()
{
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	UWorld* W = GetWorld();

	WakeTarget = Tune::WAKE_TARGET;
	Player = W->SpawnActor<AKid>(G2U(FVector(0, 1.0, 4.0)), FRotator::ZeroRotator, P);
	if (!Sim.IsEmpty())
	{
		Player->bAuto = true;
		// checks: -storyidle makes a story sim's night play like -sim none, to lose it on purpose (retries, FAILED)
		const bool bIdleNight = Sim == TEXT("story") && Mode == EPlayMode::Night && FParse::Param(FCommandLine::Get(), TEXT("storyidle"));
		// the night-village grill: bellonly = a good player told the bell from the start (wake target 0); wakeall = one
		// who wakes every house first. -waketarget=N overrides any of them
		WakeTarget = Sim == TEXT("bellonly") ? 0 : Sim == TEXT("wakeall") ? UE_ARRAY_COUNT(Tune::HOUSE_SPOTS) : WakeTarget;
		FParse::Value(FCommandLine::Get(), TEXT("waketarget="), WakeTarget);
		const bool bGood = Sim == TEXT("good") || Sim == TEXT("story") || Sim == TEXT("bellonly") || Sim == TEXT("wakeall");
		if (bGood && !bIdleNight)   // the story sim plays like a good player
		{
			Player->PHit = 0.92f;
			Player->TimingSd = 0.045f;
		}
		else if (Sim == TEXT("ok"))
		{
			Player->PHit = 0.7f;
			Player->TimingSd = 0.09f;
			Player->React = 0.6f;
		}
		else
		{
			Player->PHit = 0.0f;
			PlayerStyle = TEXT("none");   // stands about like today's idle player, never follows the guidance
		}
	}
	Player->Setup(this, true, TEXT("You"), FLinearColor(0.3f, 0.55f, 0.95f));
	Player->SetGPos(FVector(0, 0.2, 4.0));
	Player->SwimLimit = Tune::SWIM_AUTO;
	Kids.Add(Player);
	if (APlayerController* PC = W->GetFirstPlayerController())
	{
		PC->Possess(Player);
	}

	struct FBot { const TCHAR* Name; FLinearColor Color; float SlotX; };
	const FBot Bots[] = {
		{ TEXT("Ana"), FLinearColor(0.9f, 0.45f, 0.35f), -1.0f },
		{ TEXT("Ben"), FLinearColor(0.45f, 0.8f, 0.45f), 1.0f },
		{ TEXT("Caloy"), FLinearColor(0.85f, 0.75f, 0.35f), 0.0f } };
	for (int32 I = 0; I < 3; ++I)
	{
		AKid* B = W->SpawnActor<AKid>(G2U(FVector(-4.0 + I * 4.0, 1.0, 6.0)), FRotator::ZeroRotator, P);
		B->Setup(this, false, Bots[I].Name, Bots[I].Color);
		B->Slot = FVector(Bots[I].SlotX, 0, 0);
		B->React = FMath::FRandRange(0.3f, 0.7f);
		// a red circle: a friend reacts in 0.7-1.35 s, so a slam sometimes catches one (final review: friends were
		// almost never hurt, 18 of 292 grill nights; 0.55-1.25 s: 2 of 15 nights; 0.8-1.5 s: the ok style lost 0/4)
		B->SlamReact = FMath::FRandRange(0.7f, 1.35f);
		B->SwimLimit = Tune::SWIM_AUTO;
		B->SetGPos(FVector(-4.0 + I * 4.0, 0.2, 6.0));
		Kids.Add(B);
		const FLinearColor Tag = Bots[I].Color + (FLinearColor::White - Bots[I].Color) * 0.35f;
		const int32 Li = AddLabel(Bots[I].Name, FVector(0, 1.35, 0), FLinearColor(Tag.R, Tag.G, Tag.B, 1.0f), 16, false, ELabelStyle::Name);
		Labels[Li].Follow = B->GetRootComponent();
	}
}

// ------------------------------------------------------------------ sound

void ABakunawaGame::Play2D(USoundBase* S, float VolumeDb, float Pitch)
{
	if (S)
	{
		UGameplayStatics::PlaySound2D(this, S, FMath::Pow(10.0f, VolumeDb / 20.0f), Pitch);
	}
}

void ABakunawaGame::PlayAt(USoundBase* S, const FVector& PG, float VolumeDb, float UnitSize, float Pitch)
{
	if (!S)
	{
		return;
	}
	// Godot's inverse-distance falloff: full volume inside unit_size, then softly down
	const int32 Key = FMath::RoundToInt(UnitSize);
	TObjectPtr<USoundAttenuation>* Found = Attenuations.Find(Key);
	USoundAttenuation* Att = Found ? Found->Get() : nullptr;
	if (!Att)
	{
		Att = NewObject<USoundAttenuation>(this);
		FSoundAttenuationSettings& A = Att->Attenuation;
		A.bAttenuate = true;
		A.bSpatialize = true;
		A.AttenuationShape = EAttenuationShape::Sphere;
		A.AttenuationShapeExtents = FVector(UnitSize * 100.0f, 0, 0);
		A.FalloffDistance = UnitSize * 100.0f * 8.0f;
		A.DistanceAlgorithm = EAttenuationDistanceModel::NaturalSound;
		A.dBAttenuationAtMax = -24.0f;
		Attenuations.Add(Key, Att);
	}
	UGameplayStatics::PlaySoundAtLocation(this, S, G2U(PG), FMath::Pow(10.0f, VolumeDb / 20.0f), Pitch, 0.0f, Att);
}
