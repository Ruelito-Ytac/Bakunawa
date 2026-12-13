// Builds the village at runtime (main.gd: _build_env / _build_world / _build_* / _spawn_kids).
#include "BakunawaGame.h"
#include "BakunawaPlayerController.h"
#include "Dressing.h"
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
#include "Components/PointLightComponent.h"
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
	bFxGallery = FParse::Param(Cmd, TEXT("fxgallery"));
	bAnimGallery = FParse::Param(Cmd, TEXT("animgallery"));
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
	MoonLight->SetVolumetricScatteringIntensity(1.5f);
	MoonLight->SetAtmosphereSunLight(false);

	// ambient: the sky dome captured live (it uses an IsSky material)
	SkyLight = AddComp<USkyLightComponent>(this);
	SkyLight->SetMobility(EComponentMobility::Movable);
	SkyLight->SourceType = ESkyLightSourceType::SLS_CapturedScene;
	SkyLight->bRealTimeCapture = true;
	SkyLight->bLowerHemisphereIsBlack = false;
	SkyLight->SetLowerHemisphereColor(FLinearColor(0.02f, 0.03f, 0.06f));
	SkyLight->SetCastShadows(true);

	Fog = AddComp<UExponentialHeightFogComponent>(this, FVector(0, 0, -200));
	Fog->SetFogDensity(0.035f);
	Fog->SetFogHeightFalloff(0.12f);
	Fog->SetStartDistance(800.0f);
	Fog->SetFogCutoffDistance(60000.0f);   // stars and the sky dome stay clear
	Fog->SetVolumetricFog(true);
	Fog->SetVolumetricFogScatteringDistribution(0.6f);
	Fog->SetVolumetricFogExtinctionScale(0.6f);
	Fog->SetVolumetricFogDistance(9000.0f);

	// post: fixed exposure (no eye adaptation), bloom, painterly filter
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
	S.BloomIntensity = 0.9f;
	S.bOverride_BloomThreshold = true;
	S.BloomThreshold = 0.6f;
	S.bOverride_VignetteIntensity = true;
	S.VignetteIntensity = 0.55f;
	S.bOverride_MotionBlurAmount = true;
	S.MotionBlurAmount = 0.0f;
	S.bOverride_FilmGrainIntensity = true;
	S.FilmGrainIntensity = 0.0f;
	if (UMaterialInterface* Pp = Shapes::Load(TEXT("/Game/Bakunawa/Materials/PP_Painterly.PP_Painterly")))
	{
		PaintMat = UMaterialInstanceDynamic::Create(Pp, this);
		S.WeightedBlendables.Array.Add(FWeightedBlendable(1.0f, PaintMat));
	}

	// sky dome (900 m)
	SkyMat = UMaterialInstanceDynamic::Create(Shapes::Load(TEXT("/Game/Bakunawa/Materials/M_Sky.M_Sky")), this);
	SkyMat->SetVectorParameterValue(TEXT("GlowDir"), FLinearColor(G2U(Tune::MOON_POS).GetSafeNormal()));
	SkyDome = Shapes::AddMesh(this, nullptr, Shapes::SphereMesh(), FVector::ZeroVector, FVector(1800.0), FRotator::ZeroRotator, SkyMat);
	NoLumenCard(SkyDome);
	SkyDome->bVisibleInRealTimeSkyCaptures = true;

	// stars: 420 at 700 m (beyond the fog cutoff), same spread as the spike's 420 m shell
	StarMat = Shapes::Unlit(this, FLinearColor(0.85f, 0.88f, 1.0f), 4.0f);
	UInstancedStaticMeshComponent* Stars = AddComp<UInstancedStaticMeshComponent>(this);
	Stars->SetStaticMesh(Shapes::SphereMesh());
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

UProceduralMeshComponent* ABakunawaGame::Prism(const FVector& SizeG, const FVector& PosG, UMaterialInterface* Mat)
{
	// Godot PrismMesh: triangle in x/y (apex on top), extruded along z. Flat-shaded, both windings.
	const float W = SizeG.X * 0.5f, H = SizeG.Y * 0.5f, D = SizeG.Z * 0.5f;
	auto P = [&](float X, float Y, float Z) { return G2U(FVector(X, Y, Z)); };
	const FVector L0 = P(-W, -H, D), R0 = P(W, -H, D), T0 = P(0, H, D);
	const FVector L1 = P(-W, -H, -D), R1 = P(W, -H, -D), T1 = P(0, H, -D);
	TArray<FVector> V;
	TArray<int32> Tri;
	TArray<FVector> Nrm;
	auto Face = [&](std::initializer_list<FVector> Pts, const FVector& Out)
	{
		const int32 Base = V.Num();
		for (const FVector& Q : Pts)
		{
			V.Add(Q);
			Nrm.Add(Out);
		}
		const int32 Count = int32(Pts.size());
		for (int32 K = 1; K + 1 < Count; ++K)
		{
			Tri.Append({ Base, Base + K, Base + K + 1 });
			Tri.Append({ Base, Base + K + 1, Base + K });
		}
	};
	const FVector Center = P(0, 0, 0);
	auto OutN = [&](const FVector& A, const FVector& B, const FVector& C)
	{
		FVector N = FVector::CrossProduct(B - A, C - A).GetSafeNormal();
		if (FVector::DotProduct(N, (A + B + C) / 3.0 - Center) < 0.0)
		{
			N = -N;
		}
		return N;
	};
	Face({ L0, R0, T0 }, OutN(L0, R0, T0));
	Face({ L1, T1, R1 }, OutN(L1, T1, R1));
	Face({ L0, L1, R1, R0 }, OutN(L0, L1, R1));       // bottom
	Face({ L0, T0, T1, L1 }, OutN(L0, T0, T1));       // left slope
	Face({ R0, R1, T1, T0 }, OutN(R0, R1, T1));       // right slope
	UProceduralMeshComponent* M = AddComp<UProceduralMeshComponent>(this, G2U(PosG));
	M->CreateMeshSection_LinearColor(0, V, Tri, Nrm, {}, {}, {}, false);
	M->SetMaterial(0, Mat);
	M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	return M;
}

void ABakunawaGame::BuildWorld()
{
	MatWood = Shapes::Lit(this, FLinearColor(0.36f, 0.30f, 0.24f));
	MatWall = Shapes::Lit(this, FLinearColor(0.40f, 0.33f, 0.24f));   // woven bamboo
	MatRoof = Shapes::Lit(this, FLinearColor(0.24f, 0.19f, 0.13f));   // nipa thatch
	// painted ground (M_Ground: sand on the shore, dirt in the village, grass at the edges; world-aligned)
	GroundMat = UMaterialInstanceDynamic::Create(Shapes::Load(TEXT("/Game/Bakunawa/Materials/M_Ground.M_Ground")), this);
	// land (top at y=0, from the shore z=0 back to z=36)
	Shapes::Box(this, nullptr, FVector(84, 4, 36), FVector(0, -2, 18), GroundMat, true);
	BuildLand();
	BuildBank();
	SeaMat = UMaterialInstanceDynamic::Create(Shapes::Load(TEXT("/Game/Bakunawa/Materials/M_Sea.M_Sea")), this);
	MakeSea()->SetMaterial(0, SeaMat);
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
	// village drum + drummer (the beat comes from here)
	DrumMesh = Shapes::Cyl(this, nullptr, 1.1f, 1.1f, 1.4f, FVector(0, 1.0, 9.5), Shapes::Lit(this, FLinearColor(0.5f, 0.36f, 0.22f)));
	Shapes::Cyl(this, nullptr, 0.9f, 0.9f, 0.05f, FVector(0, 1.73, 9.5), Shapes::Lit(this, FLinearColor(0.75f, 0.68f, 0.55f)));
	// Lolo the drummer: a grown-up mannequin behind the drum, facing it and the sea; OnBeat plays the punch
	Drummer = NewObject<USkeletalMeshComponent>(this);
	Drummer->SetupAttachment(RootComponent);
	Mannequin::Dress(Drummer, false, 1.75f);
	Drummer->RegisterComponent();
	AddInstanceComponent(Drummer);
	Drummer->SetWorldLocation(G2U(FVector(0, 0, 10.95)));   // 0.35 m from the drum's side: his palms reach it
	Mannequin::Tint(Drummer, this, FLinearColor(0.55f, 0.5f, 0.45f));
	Drummer->SetAnimInstanceClass(UKidAnim::StaticClass());
	if (UKidAnim* A = Cast<UKidAnim>(Drummer->GetAnimInstance()))
	{
		FAnimDrive D;
		D.Hold = EAnimHold::Drum;
		A->SetDrive(D);
	}
	AddLabel(TEXT("LOLO'S DRUM"), FVector(0, 3.0, 9.5), FLinearColor(1, 0.85f, 0.6f), 56);
	// a warm lamp by the drum that pulses on every beat
	DrumLight = AddComp<UPointLightComponent>(this, G2U(FVector(0, 3.2, 10.2)));
	DrumLight->SetIntensityUnits(ELightUnits::Candelas);   // runtime-made lights default to unitless
	DrumLight->SetLightColor(FLinearColor(1.0f, 0.62f, 0.3f));
	DrumLight->SetAttenuationRadius(900.0f);
	DrumLight->SetCastShadows(false);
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

void ABakunawaGame::BuildBank()
{
	// The sand bank (Shore.h) from the land's top edge into the sea, so the land's vertical face never shows. Section 0
	// is the dry part: solid (swimmers can't swim into sand), too steep to stand on (a kid stepping off the edge slides
	// into the water as they fell in before), ignored by the camera. Section 1 is under water, no collision.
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
				Tri.Append({ A, B, Cc, B, Dd, Cc });
				Tri.Append({ A, Cc, B, B, Cc, Dd });
			}
		}
		Bank->CreateMeshSection_LinearColor(Sec, V, Tri, Nrm, {}, {}, {}, Sec == 0);
		Bank->SetMaterial(Sec, GroundMat);
	}
	Bank->SetCollisionProfileName(TEXT("BlockAll"));
	Bank->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	Bank->SetWalkableSlopeOverride(FWalkableSlopeOverride(WalkableSlope_Unwalkable, 0.0f));
	Bank->SetCastShadow(false);
	Bank->SetCanEverAffectNavigation(false);
}

void ABakunawaGame::BuildShore()
{
	// Handpainted rocks hide the land's straight edge: clusters along the waterline, gaps between them, none on the
	// docks. Bottoms sit under the water, tops just above the ground.
	UStaticMesh* Meshes[4] = { Look::Get<UStaticMesh>(Look::Rock1), Look::Get<UStaticMesh>(Look::Rock2),
		Look::Get<UStaticMesh>(Look::Rock3), Look::Get<UStaticMesh>(Look::Rock4) };
	UInstancedStaticMeshComponent* Ism[4] = {};
	for (int32 I = 0; I < 4; ++I)
	{
		Ism[I] = Meshes[I] ? AddInstanced(Meshes[I]) : nullptr;
	}
	FRandomStream R(7031);
	for (float X = -130.0f; X < 130.0f;)
	{
		bool bDock = false;
		for (float D : Tune::DOCK_XS)
		{
			bDock |= FMath::Abs(X - D) < 3.4f;
		}
		const int32 N = bDock || R.FRand() < 0.3f ? 0 : R.RandRange(2, 4);
		for (int32 K = 0; K < N; ++K)
		{
			const int32 M = R.RandRange(0, 3);
			if (!Ism[M])
			{
				continue;
			}
			const FBoxSphereBounds B = Meshes[M]->GetBounds();
			const float Width = R.FRandRange(0.7f, 1.6f) * (K == 0 ? 1.3f : 1.0f);      // metres
			const float S = Width * 100.0f / FMath::Max(1.0f, 2.0f * float(FMath::Max(B.BoxExtent.X, B.BoxExtent.Y)));
			const float Sz = S * R.FRandRange(0.6f, 0.9f);
			const float Top = R.FRandRange(0.05f, 0.45f);                                // above the ground, metres
			const float Bottom = Tune::SEA_Y - 0.6f;
			const float H = FMath::Max(Top - Bottom, 0.3f);
			const float Fit = H * 100.0f / FMath::Max(1.0f, 2.0f * float(B.BoxExtent.Z) * Sz);
			const FVector Scale(S, S, Sz * FMath::Clamp(Fit, 0.5f, 2.0f));
			const FVector P = G2U(FVector(X + R.FRandRange(-0.9f, 0.9f), 0, R.FRandRange(-0.7f, 0.25f)));
			const float Z = Bottom * 100.0f - float(B.Origin.Z - B.BoxExtent.Z) * Scale.Z;
			Ism[M]->AddInstance(FTransform(FRotator(R.FRandRange(-8.0f, 8.0f), R.FRandRange(0.0f, 360.0f), R.FRandRange(-8.0f, 8.0f)),
				FVector(P.X, P.Y, Z), Scale), true);
			X += Width * 0.6f;
		}
		X += R.FRandRange(2.5f, 7.0f);
	}
}

void ABakunawaGame::BuildDressing()
{
	UInstancedStaticMeshComponent* Ism[Dressing::Count] = {};
	UStaticMesh* Meshes[Dressing::Count] = {};
	for (const Dressing::FDressItem& It : Dressing::Layout())
	{
		const Dressing::FKindInfo& K = Dressing::Info(It.Kind);
		if (!Ism[It.Kind])
		{
			Meshes[It.Kind] = Look::Get<UStaticMesh>(K.Path);
			if (!Meshes[It.Kind])
			{
				continue;
			}
			Ism[It.Kind] = AddInstanced(Meshes[It.Kind]);
			Ism[It.Kind]->SetCastShadow(K.bShadow);
			if (!K.bShadow)
			{
				Ism[It.Kind]->SetCullDistances(5000, 7000);   // grass and flowers fade out past ~60 m
			}
		}
		// scale the mesh to the kind's size in metres (packs are authored at different scales), bottom on the ground
		const FBoxSphereBounds B = Meshes[It.Kind]->GetBounds();
		const float Ref = K.bByHeight ? 2.0f * float(B.BoxExtent.Z) : 2.0f * float(FMath::Max(B.BoxExtent.X, B.BoxExtent.Y));
		const float S = K.SizeM * It.Scale * 100.0f / FMath::Max(1.0f, Ref);
		FVector P = G2U(It.PosG);
		P.Z -= float(B.Origin.Z - B.BoxExtent.Z) * S;
		Ism[It.Kind]->AddInstance(FTransform(FRotator(0, It.YawDeg, 0), P, FVector(S)), true);
	}
}

void ABakunawaGame::BuildMoon()
{
	MoonMat = UMaterialInstanceDynamic::Create(Shapes::Load(TEXT("/Game/Bakunawa/Materials/M_Moon.M_Moon")), this);
	MoonMat->SetScalarParameterValue(TEXT("Radius"), Tune::MOON_R * 100.0f);
	Moon = Shapes::AddMesh(this, nullptr, Shapes::SphereMesh(), G2U(Tune::MOON_POS), FVector(2.0f * Tune::MOON_R),
		FRotator::ZeroRotator, MoonMat);
	NoLumenCard(Moon);
}

void ABakunawaGame::BuildBell()
{
	Bell.Pos = Tune::BELL_POS;
	Bell.Root = NewObject<USceneComponent>(this);
	Bell.Root->SetupAttachment(RootComponent);
	Bell.Root->SetRelativeLocation(G2U(Tune::BELL_POS));
	Bell.Root->RegisterComponent();
	AddInstanceComponent(Bell.Root);
	for (float Sz : { -1.4f, 1.4f })
	{
		Shapes::Box(this, Bell.Root, FVector(0.3, 3.6, 0.3), FVector(0, 1.8, Sz), MatWood);
	}
	Shapes::Box(this, Bell.Root, FVector(0.3, 0.3, 3.2), FVector(0, 3.6, 0), MatWood);
	Bell.Mesh = Shapes::Cyl(this, Bell.Root, 0.35f, 0.85f, 1.3f, FVector(0, 2.7, 0),
		Shapes::Lit(this, FLinearColor(0.85f, 0.7f, 0.3f), 0.4f, 0.6f));
	Shapes::Disc(this, Bell.Root, 2.6f, FVector(0, 0.03, 0), Shapes::Flat(this, FLinearColor(0.85f, 0.7f, 0.3f, 0.18f)));
	AddLabel(TEXT("BELL"), Tune::BELL_POS + FVector(0, 4.3, 0), FLinearColor(1, 0.85f, 0.5f), 44);
}

int32 ABakunawaGame::AddLabel(const FString& Text, const FVector& PosG, const FLinearColor& Col, float Size, bool bThrough)
{
	FWorldLabel L;
	L.Text = Text;
	L.PosG = PosG;
	L.Color = Col;
	L.Size = Size;
	L.bThrough = bThrough;
	return Labels.Add(L);
}

void ABakunawaGame::BuildHouses()
{
	// Proportions checked against the 1.65 m mannequin kids (2026-12-13): slim posts, thin floor, a real doorway and
	// ladder. Floor top stays at 2.25 m (bots and villagers walk under it), walls 2.6 m, roof peak 7.05 m.
	UMaterialInstanceDynamic* MatDoor = Shapes::Lit(this, FLinearColor(0.10f, 0.07f, 0.05f));
	constexpr float FLOOR_TOP = 2.25f, FLOOR_T = 0.16f;
	constexpr float DOOR_X = -1.0f, DOOR_W = 0.9f, DOOR_H = 1.85f;   // door left of centre, window right of it
	for (const FVector2D& Sp : Tune::HOUSE_SPOTS)
	{
		const float Hx = Sp.X, Hz = Sp.Y;
		const float PostH = FLOOR_TOP - FLOOR_T;
		for (float Cx : { -2.3f, 0.0f, 2.3f })
		{
			for (float Cz : { -1.8f, 1.8f })
			{
				Shapes::Box(this, nullptr, FVector(0.16, PostH, 0.16), FVector(Hx + Cx, PostH * 0.5f, Hz + Cz), MatWood);
			}
		}
		Shapes::Box(this, nullptr, FVector(5.0, FLOOR_T, 4.0), FVector(Hx, FLOOR_TOP - FLOOR_T * 0.5f, Hz), MatWood);
		Shapes::Box(this, nullptr, FVector(4.6, 2.6, 3.6), FVector(Hx, 3.55, Hz), MatWall);
		// doorway on the sea-facing wall (front face at Hz - 1.8): dark door, wood jambs and lintel
		const float DoorY = FLOOR_TOP + DOOR_H * 0.5f;
		Shapes::Box(this, nullptr, FVector(DOOR_W, DOOR_H, 0.06), FVector(Hx + DOOR_X, DoorY, Hz - 1.82), MatDoor);
		for (float Jx : { -1.0f, 1.0f })
		{
			Shapes::Box(this, nullptr, FVector(0.1, DOOR_H + 0.1, 0.1), FVector(Hx + DOOR_X + Jx * (DOOR_W * 0.5f + 0.05f), DoorY + 0.05f, Hz - 1.84), MatWood);
		}
		Shapes::Box(this, nullptr, FVector(DOOR_W + 0.3, 0.1, 0.1), FVector(Hx + DOOR_X, FLOOR_TOP + DOOR_H + 0.05f, Hz - 1.84), MatWood);
		// ladder: two rails leaning from the ground up to the floor edge (Hz - 2.0), five rungs
		{
			const float Run = 0.8f;
			const float Len = FMath::Sqrt(FLOOR_TOP * FLOOR_TOP + Run * Run);
			const float Lean = FMath::RadiansToDegrees(FMath::Atan2(Run, FLOOR_TOP));   // +pitch tips the top toward the house
			for (float Rx : { -0.35f, 0.35f })
			{
				Shapes::AddMesh(this, nullptr, Shapes::CubeMesh(), G2U(FVector(Hx + DOOR_X + Rx, FLOOR_TOP * 0.5f, Hz - 2.0f - Run * 0.5f)),
					FVector(0.08, 0.08, Len), FRotator(Lean, 0, 0), MatWood);
			}
			for (int32 K = 1; K <= 5; ++K)
			{
				const float T = K / 6.0f;
				Shapes::Box(this, nullptr, FVector(0.76, 0.06, 0.08), FVector(Hx + DOOR_X, FLOOR_TOP * T, Hz - 2.0f - Run * (1.0f - T)), MatWood);
			}
		}
		// invisible blocker: stops you (and the camera), bots walk through (ECC_Destructible)
		UStaticMeshComponent* Hc = Shapes::Box(this, nullptr, FVector(5.0, 5.2, 4.0), FVector(Hx, 2.6, Hz), nullptr, true);
		Hc->SetCollisionObjectType(ECC_Destructible);
		Hc->SetHiddenInGame(true);
		Hc->SetCastShadow(false);
		Prism(FVector(5.8, 2.2, 4.6), FVector(Hx, 5.95, Hz), MatRoof);
		// window faces the sea
		FHouse H;
		H.Id = Houses.Num();
		H.Win = Shapes::Lit(this, FLinearColor(0.05f, 0.05f, 0.06f), 0.6f);
		Shapes::Box(this, nullptr, FVector(1.4, 0.9, 0.1), FVector(Hx + 1.1, 3.7, Hz - 1.83), H.Win);
		H.WinLight = AddComp<UPointLightComponent>(this, G2U(FVector(Hx + 1.1, 3.0, Hz - 4.2)));   // 2 m out: spills on the ground, does not blow out its own wall
		H.WinLight->SetIntensityUnits(ELightUnits::Candelas);   // runtime-made lights default to unitless
		H.WinLight->SetLightColor(FLinearColor(1.0f, 0.7f, 0.35f));
		H.WinLight->SetAttenuationRadius(800.0f);
		H.WinLight->SetCastShadows(false);
		H.WinLight->SetVisibility(false);
		H.Pos = FVector(Hx, 0, Hz);
		H.Door = FVector(Hx, 0, Hz - 3.0);
		H.Need = Tune::WAKE_NEED;
		H.Mark = Shapes::Disc(this, nullptr, Tune::WAKE_R, H.Door + FVector(0, 0.04, 0), Shapes::Flat(this, FLinearColor(0.6f, 0.7f, 1.0f, 0.10f)));
		H.Zzz = AddLabel(TEXT("Zzz"), FVector(Hx, 7.8, Hz), FLinearColor(0.75f, 0.85f, 1.0f), 110, true);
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
	V.Mark = AddLabel(TEXT("!"), FVector(0, V.Tall + 0.6f, 0), FLinearColor(1.0f, 0.45f, 0.3f), 96);
	Labels[V.Mark].Follow = V.Node;
	Labels[V.Mark].bVisible = false;
	const int32 Vi = Villagers.Add(V);
	H.Fam.Add(Vi);
}

void ABakunawaGame::BuildTorches()
{
	FlameMat = Shapes::Unlit(this, FLinearColor(1.0f, 0.55f, 0.15f), 2.5f);
	for (const FVector& Tp : Tune::TORCH_SPOTS)
	{
		Shapes::Cyl(this, nullptr, 0.08f, 0.1f, 2.2f, Tp + FVector(0, 1.1, 0), MatWood);
		FTorch T;
		T.Pos = Tp;
		T.Flame = Shapes::Ball(this, nullptr, 0.22f, Tp + FVector(0, 2.35, 0), FlameMat);
		T.Flame->SetCastShadow(false);
		T.Light = AddComp<UPointLightComponent>(this, G2U(Tp + FVector(0, 2.5, 0)));
		T.Light->SetIntensityUnits(ELightUnits::Candelas);   // runtime-made lights default to unitless
		T.Light->SetLightColor(FLinearColor(1.0f, 0.62f, 0.3f));
		T.Light->SetAttenuationRadius(Tune::TORCH_LIGHT_R * 100.0f);
		T.Light->SetSourceRadius(15.0f);
		T.Light->SetCastShadows(true);
		T.Light->SetVolumetricScatteringIntensity(2.0f);
		T.Mark = AddLabel(TEXT("TORCH OUT"), Tp + FVector(0, 3.3, 0), FLinearColor(1.0f, 0.4f, 0.3f), 54, true);
		Labels[T.Mark].bVisible = false;
		Torches.Add(T);
	}
}

void ABakunawaGame::BuildSpots()
{
	// where awake families stand and bang: two rows along the shore
	for (int32 Row = 0; Row < 2; ++Row)
	{
		const double Z = 4.6 + Row * 2.1;
		for (double X = -38.0 + Row * 1.6; X <= 38.0; X += 3.2)
		{
			Spots.Add({ FVector(X, 0, Z), false });
		}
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

	Player = W->SpawnActor<AKid>(G2U(FVector(0, 1.0, 4.0)), FRotator::ZeroRotator, P);
	if (!Sim.IsEmpty())
	{
		Player->bAuto = true;
		if (Sim == TEXT("good"))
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
		B->SwimLimit = Tune::SWIM_AUTO;
		B->SetGPos(FVector(-4.0 + I * 4.0, 0.2, 6.0));
		Kids.Add(B);
		const FLinearColor Tag = Bots[I].Color + (FLinearColor::White - Bots[I].Color) * 0.35f;
		const int32 Li = AddLabel(Bots[I].Name, FVector(0, 1.35, 0), FLinearColor(Tag.R, Tag.G, Tag.B, 1.0f), 16);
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
