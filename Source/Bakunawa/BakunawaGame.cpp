#include "BakunawaGame.h"
#include "Misc/Parse.h"
#include "Misc/CommandLine.h"
#include "HouseKit.h"
#include "BakunawaHUD.h"
#include "BakunawaPlayerController.h"
#include "Look.h"
#include "Kid.h"
#include "KidAnim.h"
#include "Serpent.h"
#include "Mannequin.h"
#include "Shapes.h"
#include "Tune.h"
#include "VillageGeo.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "HAL/PlatformTime.h"
#include "Kismet/GameplayStatics.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"
#include "NiagaraComponent.h"

DEFINE_LOG_CATEGORY(LogBakunawa);

static const FLinearColor WHITE(1, 1, 1);

static float AudioLatencySeconds()
{
	// Sound reaches the speakers about one mixer buffer queue after it is started.
	int32 Frames = 1024, Buffers = 1, Rate = 48000;
	const TCHAR* Sec = TEXT("/Script/WindowsTargetPlatform.WindowsTargetSettings");
	GConfig->GetInt(Sec, TEXT("AudioCallbackBufferFrameSize"), Frames, GEngineIni);
	GConfig->GetInt(Sec, TEXT("AudioNumBuffersToEnqueue"), Buffers, GEngineIni);
	GConfig->GetInt(Sec, TEXT("AudioSampleRate"), Rate, GEngineIni);
	return float(Frames) * float(FMath::Max(1, Buffers)) / float(FMath::Max(8000, Rate));
}

ABakunawaGame::ABakunawaGame()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PrePhysics;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ABakunawaGame::BeginPlay()
{
	Super::BeginPlay();
	ParseArgs();
	{
		FString UrlMode = GetWorld()->URL.GetOption(TEXT("mode="), TEXT(""));
		StoryDaySecs = FCString::Atof(GetWorld()->URL.GetOption(TEXT("day="), TEXT("0")));
		NightsLost = FCString::Atoi(GetWorld()->URL.GetOption(TEXT("nights="), TEXT("0")));
		FParse::Value(FCommandLine::Get(), TEXT("-mode="), UrlMode);   // test runs: -mode=day|night|match
		Mode = PlayMode::Resolve(Sim, UrlMode);
		UE_LOG(LogBakunawa, Display, TEXT("play mode %d (sim '%s', mode '%s')"), int32(Mode), *Sim, *UrlMode);
	}
	LoadPrefs();   // the lane style, prompts, timing offset and volume (Settings.h)
	BuildEnv();
	BuildWorld();
	BuildMoon();
	BuildBell();
	BuildHouses();
	BuildTorches();
	BuildSpots();
	LoadSounds();
	PreloadFx();
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Serpent = GetWorld()->SpawnActor<ASerpent>(FVector::ZeroVector, FRotator::ZeroRotator, P);
	Serpent->Setup(Tune::MOON_POS);
	SpawnKids();
	BuildStoryProps();
	if (!ShotView.IsEmpty())
	{
		TArray<FString> V;
		ShotView.ParseIntoArray(V, TEXT(","));
		if (V.Num() == 5)
		{
			const FVector PosG(FCString::Atod(*V[0]), FCString::Atod(*V[1]), FCString::Atod(*V[2]));
			ACameraActor* Cam = GetWorld()->SpawnActor<ACameraActor>(G2U(PosG), FRotator(FCString::Atod(*V[4]), FCString::Atod(*V[3]), 0.0), P);
			Cam->GetCameraComponent()->SetFieldOfView(90.0f);
			if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
			{
				PC->SetViewTarget(Cam);
			}
		}
	}
	if (Speed != 1.0f)
	{
		UGameplayStatics::SetGlobalTimeDilation(this, Speed);
	}
	LastTickReal = FPlatformTime::Seconds();
	if (Mode == EPlayMode::Menu)
	{
		BeginMenu();
		return;
	}
	if (Mode == EPlayMode::Day)
	{
		BeginDay();
		return;
	}
	Banner(TEXT("WASD move · Mouse look · Space jump · at a door or the bell: CLICK / J ON THE DRUM BEAT"), WHITE, 6.0f);
}

void ABakunawaGame::EndPlay(const EEndPlayReason::Type Reason)
{
	Super::EndPlay(Reason);
}

ABakunawaHUD* ABakunawaGame::Hud() const
{
	APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	return PC ? Cast<ABakunawaHUD>(PC->GetHUD()) : nullptr;
}

void ABakunawaGame::Restart()
{
	if (Mode == EPlayMode::Night)
	{
		// the chapter's night again: the day's time and the nights so far carry (a night that reached the Rise counts,
		// so the next Rise is a corner line, not the page again)
		Go(EPlayMode::Night, Story::RetryOptions(StoryDaySecs, Story::NightsForRetry(NightsLost, Tips.Told(ETip::Rise))));
		return;
	}
	Go(Mode);
}

void ABakunawaGame::Go(EPlayMode M, const FString& Extra)
{
	UGameplayStatics::SetGlobalTimeDilation(this, 1.0f);
	const FString Options = PlayMode::Option(M) + (Extra.IsEmpty() ? FString() : TEXT("?") + Extra);
	UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this)), true, Options);
}

// ------------------------------------------------------------------ beat clock

double ABakunawaGame::PlayerHitTime(double PressSeconds) const
{
	// Clock was last advanced at LastTickReal; the press happened (PressSeconds - LastTickReal) later.
	const double Since = (PressSeconds - LastTickReal) * Speed;
	return Clock + Since - InputShift();
}

double ABakunawaGame::InputShift() const
{
	static const float Latency = AudioLatencySeconds();
	return Latency + UserOffsetMs / 1000.0;
}

void ABakunawaGame::UpdateBeat()
{
	while (Clock >= Beat.BeatTime(Beat.NextN))
	{
		const int32 N = Beat.NextN;
		Beat.NextN += 1;
		OnBeat(N);
	}
	ABakunawaHUD* H = Hud();
	if (!H)
	{
		return;
	}
	// the rhythm lane: shown while you stand in a rhythm spot, its circles on the drum's beats
	H->LaneBeat = Beat;
	H->LaneClock = Clock;
	H->LaneShift = InputShift();
	H->LaneCallFirst = State == EMatchState::Call ? CallFirst : -1;
	const Rhythm::ESpot S = (Player && !bOver) ? SpotOf(Player) : Rhythm::ESpot::None;
	H->bLane = S != Rhythm::ESpot::None;
	if (S == Rhythm::ESpot::Lesson)
	{
		H->LaneLabel.Reset();
		if (Mode == EPlayMode::Day && Day.Step == EStep::Lamps)
		{
			H->LaneLabel = FString::Printf(TEXT("Ilaw %d/%d"), DayIn.Lamps, Story::LAMPS_NEEDED);
		}
	}
	else if (S == Rhythm::ESpot::Call)
	{
		H->LaneLabel = TEXT("I-BA-LIK!");
	}
	else if (S == Rhythm::ESpot::Bell)
	{
		H->LaneLabel = TEXT("KAMPANA");
	}
	else if (S == Rhythm::ESpot::Heal)
	{
		H->LaneLabel = TEXT("GAMOT · HEAL");
	}
	else if (S == Rhythm::ESpot::Door)
	{
		if (const FHouse* Hs = HouseNear(Player->GPos()))
		{
			H->LaneLabel = FString::Printf(TEXT("Gising %d/%d"), int32(Hs->Progress), int32(Hs->Need));
		}
	}
}

void ABakunawaGame::OnBeat(int32 N)
{
	const bool bAccent = N % 4 == 0;
	Play2D(SDrum, State == EMatchState::Call ? 3.0f : (bAccent ? 0.0f : -4.0f));
	ABakunawaHUD* H = Hud();
	BeatFlash = 1.0f;
	DrumPunch = 1.0f;
	if (UKidAnim* A = Drummer ? Cast<UKidAnim>(Drummer->GetAnimInstance()) : nullptr)
	{
		A->Strike(bAccent);   // Lolo hits the drum on the beat (both hands on the accent)
	}
	Pending.FindOrAdd(N);
	// the awake village bangs along
	int32 Banging = 0;
	for (FVillager& V : Villagers)
	{
		if (V.State == EVillagerState::Banging && !V.bFrozen)
		{
			V.Hop = 1.0f;
			V.Sway = -V.Sway;   // a little step the other way on every beat
			Banging += 1;
			if (UKidAnim* A = V.Skel ? Cast<UKidAnim>(V.Skel->GetAnimInstance()) : nullptr)
			{
				A->Strike(bAccent);
			}
		}
	}
	if (Banging > 0)
	{
		Play2D(SPot, -22.0f + 16.0f * FMath::Min(1.0f, Banging / 16.0f), FMath::FRandRange(0.8f, 1.15f));
	}
	for (AKid* K : Kids)
	{
		K->OnBeat(Beat.BeatTime(Beat.NextN));
		if (State == EMatchState::Spit)
		{
			if (UKidAnim* A = Cast<UKidAnim>(K->GetMesh()->GetAnimInstance()))
			{
				A->Strike(bAccent);   // the saved village bounces on the beat
			}
		}
	}
	if (State == EMatchState::Call && H)
	{
		H->CallIndex = FMath::Clamp(N + 1 - CallFirst, -1, 3);
	}
}

// ------------------------------------------------------------------ actions

void ABakunawaGame::KidAction(AKid* Kid, double T)
{
	if (bOver || Kid->SwimT >= 0.0f)
	{
		return;
	}
	if (StoryPull(Kid, T) || StoryLamp(Kid, T))
	{
		return;
	}
	if (Mode == EPlayMode::Day && Kid != Player)
	{
		if (SpotOf(Kid) != Rhythm::ESpot::None)
		{
			KidHit(Kid, T);   // the day's tasks are yours: friends only bang their pots
		}
		return;
	}
	if (PullNear(Kid))
	{
		return;
	}
	const int32 Tc = UnlitTorchNear(Kid->GPos());
	if (Tc >= 0)
	{
		Relight(Tc, Kid);
		return;
	}
	// away from the bell, a door that can be woken, THE CALL and the lessons a click does nothing: no hit, no MISS
	if (SpotOf(Kid) != Rhythm::ESpot::None)
	{
		KidHit(Kid, T);
	}
}

Rhythm::ESpot ABakunawaGame::SpotOf(const AKid* Kid) const
{
	Rhythm::FSpotIn In;
	In.KidG = Kid->GPos();
	In.bDry = Kid->SwimT < 0.0f;
	In.bCall = Mode != EPlayMode::Day && State == EMatchState::Call;
	In.bLesson = Mode == EPlayMode::Day && (Day.Step == EStep::DrumAlong
		|| (Day.Step == EStep::PullBangka && FlatDist(In.KidG, BangkaG()) <= Story::PULL_R)
		|| (Day.Step == EStep::Lamps && LampNear(In.KidG) >= 0));
	for (const FHouse& H : Houses)
	{
		if (H.State != EHouseState::Awake && WakeAllowed(H) && (Kid == Player || Mode == EPlayMode::Day))
		{
			In.WakeDoors.Add(H.Door);   // only you wake houses at night
		}
	}
	In.Injured = InjuredFor(Kid);
	return Rhythm::Spot(In);
}

void ABakunawaGame::KidHit(AKid* Kid, double T)
{
	const FJudge J = JudgeHit(Beat, T);
	const int32 N = J.Beat;
	const bool bAtBell = AtBell(Kid);
	if (bAtBell)
	{
		PlayAt(SBell, Tune::BELL_POS + FVector(0, 2, 0), 0.0f, 18.0f);
		Bell.Punch = 1.0f;
	}
	else
	{
		Kid->PlayPot();
	}
	if (Kid == Player)
	{
		if (ABakunawaHUD* H = Hud())
		{
			H->LaneHit(N, J.Quality);
		}
		if (J.Quality <= 0.0f) Stats.Miss += 1;
		else if (J.Quality >= 1.0f) Stats.Perfect += 1;
		else Stats.Good += 1;
		if (!Kid->bAuto)
		{
			if (ABakunawaHUD* H = Hud())
			{
				H->Judge(FString::Printf(TEXT("%s  %+d ms"), *J.Word, int32(J.Offset * 1000.0)), J.Color);
			}
		}
	}
	if (J.Quality <= 0.0f)
	{
		Kid->LockUntil = Clock + Beat.Period * 0.5;
		return;
	}
	if (Mode == EPlayMode::Day && Kid == Player)
	{
		DayIn.GoodHits += 1;
		DayIn.BellHits += bAtBell ? 1 : 0;
	}
	TArray<FPendingHit>& Hits = Pending.FindOrAdd(N);
	for (const FPendingHit& Ph : Hits)
	{
		if (Ph.Kid == Kid)
		{
			return;
		}
	}
	Hits.Add({ Kid, (bAtBell ? Tune::BELL_STRENGTH : Tune::POT_STRENGTH) * J.Quality, bAtBell });
	// the night village: a good beat beside someone hurt helps them up (it still counts as noise)
	HealNear(Kid);
	// waking: bang at a sleeping house's door (once the eclipse has started). Only you wake houses: the villagers open
	// their doors to Lola's grandchild, your friends ring the bell, heal and relight torches (2026-12-15)
	if (Kid != Player)
	{
		return;
	}
	FHouse* House = HouseNear(Kid->GPos());
	if (House)
	{
		AddWake(*House, J.Quality, Kid);
	}
	if (bAtBell)
	{
		for (FHouse& H : Houses)
		{
			if (H.State != EHouseState::Awake && FVector::Dist(H.Pos, Tune::BELL_POS) < Tune::BELL_WAKE_R
				&& (Mode != EPlayMode::Day || WakeAllowed(H)))
			{
				AddWake(H, Tune::BELL_WAKE * J.Quality, Kid);
			}
		}
	}
}

void ABakunawaGame::AddWake(FHouse& H, float Add, AKid* Kid)
{
	if (H.State == EHouseState::Awake)
	{
		return;
	}
	H.Progress += Add;
	if (H.Progress >= H.Need)
	{
		Wake(H, Kid);
	}
	else
	{
		HouseLabel(H);
	}
}

void ABakunawaGame::Wake(FHouse& H, AKid* Kid)
{
	H.State = EHouseState::Awake;
	H.Progress = 0.0f;
	Fx(Look::FxLevelUp, H.Door);
	LanternOn(H);
	for (int32 Vi : H.Fam)
	{
		FVillager& V = Villagers[Vi];
		V.State = EVillagerState::Walking;
		V.Pos = H.Door + FVector(FMath::FRandRange(-0.8f, 0.8f), 0, FMath::FRandRange(-0.5f, 0.5f));
		V.Node->SetVisibility(true, true);
		V.Spot = FreeSpot(H.Door);
	}
	HouseLabel(H);
	if (Kid == Player)
	{
		Stats.Woke += 1;
		if (ABakunawaHUD* Hd = Hud())
		{
			Hd->Pop(TEXT("GISING!  +2 villagers"), FLinearColor(0.7f, 1.0f, 0.6f));
		}
	}
}

void ABakunawaGame::LanternOn(FHouse& H)
{
	const FLinearColor Warm(1.0f, 0.75f, 0.35f);
	Shapes::SetColor(H.Win, Warm);
	Shapes::SetEmissive(H.Win, Warm, 1.0f);   // warm, not blown to white
	if (H.WinLight)
	{
		H.WinLight->SetVisibility(true);
	}
}

void ABakunawaGame::HouseLabel(FHouse& H)
{
	FWorldLabel& Z = Labels[H.Zzz];
	if (H.State == EHouseState::Awake)
	{
		Z.bVisible = false;
		H.Mark->SetVisibility(false);
		return;
	}
	Z.bVisible = true;
	// the ring says "bang here": in the day only where a bang wakes the house (the Wake step's house)
	H.Mark->SetVisibility(Mode != EPlayMode::Day || WakeAllowed(H));
	const bool bStirring = H.State != EHouseState::Sleep;
	Z.Color = bStirring ? FLinearColor(1.0f, 0.65f, 0.35f) : FLinearColor(0.75f, 0.85f, 1.0f);
	Z.Text = TEXT("Zzz");
	Z.Pips = int32(H.Progress);   // the bangs so far, as pips under the Zzz
	Z.PipsOf = H.Progress > 0.0f ? int32(H.Need) : 0;
	Shapes::SetRing(H.MarkMat, DoorRing(bStirring || H.Progress > 0.0f));
}

int32 ABakunawaGame::FreeSpot(const FVector& From)
{
	int32 Best = -1;
	double Bd = TNumericLimits<double>::Max();
	for (int32 I = 0; I < Spots.Num(); ++I)
	{
		if (Spots[I].bTaken)
		{
			continue;
		}
		const double D = FVector::Dist(Spots[I].Pos, From);
		if (D < Bd)
		{
			Bd = D;
			Best = I;
		}
	}
	if (Best >= 0)
	{
		Spots[Best].bTaken = true;
	}
	return Best;
}

FHouse* ABakunawaGame::HouseNear(const FVector& P)
{
	FHouse* Best = nullptr;
	float Bd = Tune::WAKE_R;
	for (FHouse& H : Houses)
	{
		if (H.State == EHouseState::Awake || !WakeAllowed(H))
		{
			continue;
		}
		const float D = FlatDist(P, H.Door);
		if (D < Bd)
		{
			Bd = D;
			Best = &H;
		}
	}
	return Best;
}

bool ABakunawaGame::AtBell(const AKid* Kid) const
{
	return Rhythm::AtBell(Kid->GPos(), Kid->SwimT < 0.0f);   // everyone in reach rings it
}

AKid* ABakunawaGame::SwimmerNear(const AKid* Kid) const
{
	for (AKid* K : Kids)
	{
		if (K != Kid && K->SwimT >= 0.0f && FlatDist(K->GPos(), Kid->GPos()) < Tune::PULL_R)
		{
			return K;
		}
	}
	return nullptr;
}

bool ABakunawaGame::PullNear(AKid* Kid)
{
	if (bOver || Kid->SwimT >= 0.0f)
	{
		return false;
	}
	if (AKid* Sw = SwimmerNear(Kid))
	{
		Pull(Sw, Kid);
		return true;
	}
	return false;
}

void ABakunawaGame::UpdateSwimmerCalls()
{
	if (HelpLabels.Num() != Kids.Num())
	{
		HelpLabels.Reset();
		HelpCycles.Reset();
		for (AKid* K : Kids)
		{
			// over the story's gold marker (2.4 m), which marks Caloy in the day
			const int32 Li = AddLabel(TEXT("Tulong! · Help!"), FVector(0, 3.1, 0), FLinearColor::White, 40, true, ELabelStyle::Alert);
			Labels[Li].Follow = K->GetRootComponent();
			Labels[Li].bVisible = false;
			HelpLabels.Add(Li);
			HelpCycles.Add(-1);
		}
	}
	const AKid* Reach = Player ? SwimmerNear(Player) : nullptr;
	for (int32 I = 0; I < Kids.Num(); ++I)
	{
		AKid* K = Kids[I];
		FWorldLabel& L = Labels[HelpLabels[I]];
		L.bVisible = false;
		if (K == Player || K->SwimT < 0.0f || bOver)
		{
			HelpCycles[I] = -1;
			continue;
		}
		if (K == Reach && Player->SwimT < 0.0f)
		{
			if (Mode != EPlayMode::Day)   // in the day the gold marker over Caloy says it
			{
				L.Text = TEXT("CLICK!");
				L.Color = FLinearColor(1.0f, 0.82f, 0.3f);
				L.Size = 46.0f + 8.0f * FMath::Sin(float(Clock) * 8.0f);
				L.bVisible = true;
			}
			continue;
		}
		const int32 Cycle = FMath::FloorToInt(K->SwimT / 3.0f);
		if (Cycle != HelpCycles[I])
		{
			HelpCycles[I] = Cycle;
			PlayAt(SSplash, K->GPos(), -6.0f);
		}
		L.Text = TEXT("Tulong! · Help!");
		L.Color = FLinearColor::White;
		L.Size = 40.0f;
		L.bVisible = FMath::Fmod(K->SwimT, 3.0f) < 2.2f;
	}
}

void ABakunawaGame::Pull(AKid* Sw, AKid* Kid)
{
	Sw->PullOut();
	ABakunawaHUD* H = Hud();
	if (Kid == Player)
	{
		Stats.Pulled += 1;
		if (H) H->Pop(FString::Printf(TEXT("You pulled %s out!"), *Sw->KidName), FLinearColor(0.6f, 0.9f, 1.0f));
	}
	else if (Sw == Player)
	{
		if (H) H->Pop(FString::Printf(TEXT("%s pulled you out!"), *Kid->KidName), FLinearColor(0.6f, 0.9f, 1.0f));
	}
}

int32 ABakunawaGame::UnlitTorchNear(const FVector& P) const
{
	for (int32 I = 0; I < Torches.Num(); ++I)
	{
		if (!Torches[I].bLit && FlatDist(P, Torches[I].Pos) < Tune::TORCH_USE_R)
		{
			return I;
		}
	}
	return -1;
}

void ABakunawaGame::Relight(int32 TorchIdx, AKid* Kid)
{
	FTorch& T = Torches[TorchIdx];
	T.bLit = true;
	T.Flame->SetVisibility(true);
	T.Light->SetVisibility(true);
	Labels[T.Mark].bVisible = false;
	UpdateFrozen();
	if (Kid == Player)
	{
		Stats.Relit += 1;
		if (ABakunawaHUD* H = Hud()) H->Pop(TEXT("Torch relit!"), FLinearColor(1.0f, 0.8f, 0.4f));
	}
}

void ABakunawaGame::Douse(FTorch& T)
{
	T.bLit = false;
	T.Flame->SetVisibility(false);
	T.Light->SetVisibility(false);
	Labels[T.Mark].bVisible = true;
}

bool ABakunawaGame::LitNear(const FVector& P) const
{
	for (const FTorch& T : Torches)
	{
		if (T.bLit && FlatDist(P, T.Pos) < Tune::TORCH_LIGHT_R)
		{
			return true;
		}
	}
	return false;
}

void ABakunawaGame::UpdateFrozen()
{
	for (FVillager& V : Villagers)
	{
		V.bFrozen = V.State == EVillagerState::Banging && !LitNear(V.Pos);
		Labels[V.Mark].bVisible = V.bFrozen;
	}
}

// ------------------------------------------------------------------ noise

int32 ABakunawaGame::BangingCount() const
{
	int32 C = 0;
	for (const FVillager& V : Villagers)
	{
		C += (V.State == EVillagerState::Banging && !V.bFrozen) ? 1 : 0;
	}
	return C;
}

int32 ABakunawaGame::AwakeCount() const
{
	int32 C = 0;
	for (const FVillager& V : Villagers)
	{
		C += (V.State == EVillagerState::Banging || V.State == EVillagerState::Walking) ? 1 : 0;
	}
	return C;
}

int32 ABakunawaGame::FrozenCount() const
{
	int32 C = 0;
	for (const FVillager& V : Villagers)
	{
		C += V.bFrozen ? 1 : 0;
	}
	return C;
}

void ABakunawaGame::ResolveBeats()
{
	TArray<int32> Keys;
	Pending.GetKeys(Keys);
	Keys.Sort();
	ABakunawaHUD* Hd = Hud();
	for (int32 N : Keys)
	{
		if (Clock < Beat.BeatTime(N) + Tune::GOOD_WIN + 0.02)
		{
			continue;
		}
		TArray<FPendingHit> Hits = Pending.FindAndRemoveChecked(N);
		const int32 Count = Hits.Num();
		bool bWithYou = false;
		for (const FPendingHit& H : Hits)
		{
			bWithYou |= H.Kid == Player;
		}
		if (State == EMatchState::Bite)
		{
			// the beat's noise flies to the Bakunawa as waves: they push the moon back when they land (TickWaves)
			TArray<Waves::FHitIn, TInlineAllocator<4>> WaveHits;
			for (const FPendingHit& Ph : Hits)
			{
				WaveHits.Add({ Ph.Kid ? Ph.Kid->GPos() : FVector::ZeroVector, Ph.Noise, Ph.bBell, Ph.Kid == Player });
			}
			TArray<FVector, TInlineAllocator<32>> Drummers;
			FVector Crowd = FVector::ZeroVector;
			for (const FVillager& V : Villagers)
			{
				if (V.State == EVillagerState::Banging && !V.bFrozen)
				{
					Drummers.Add(V.Pos);
					Crowd += V.Pos;
				}
			}
			const int32 Nd = Drummers.Num();
			Crowd = Nd > 0 ? Crowd / double(Nd) : FVector::ZeroVector;
			bool bLed = false;   // you rang the bell on this beat: the village follows it (BELL_LEAD), its notes turn gold
			for (const Waves::FWave& W : Waves::FromBeat(WaveHits, BangingCount(), Crowd, Clock))
			{
				Share.Add(W);
				InFlight.Add(W);
				bLed |= W.Kind == Waves::EKind::Village && W.bLed;
				if (W.Kind != Waves::EKind::Village)
				{
					const bool bBellWave = W.Kind == Waves::EKind::Bell;
					// the bell's wave: the pack's lightning turned gold, bigger; a pot's: the pack's notes
					LaunchWaveFx(bBellWave ? Look::FxBellWave : Look::FxNotes, W.From, bBellWave ? 2.0f : 1.0f,
						bBellWave ? FLinearColor(1.0f, 0.62f, 0.12f) : FLinearColor::Transparent, W.Source == Waves::ESource::Player);
				}
			}
			// the village's look: warm amber notes from up to 3 drummers (taking turns), and the crowd's big wave on the bar
			const FLinearColor VillageTint = bLed ? FLinearColor(1.0f, 0.62f, 0.12f) : FLinearColor(1.0f, 0.42f, 0.16f);
			for (int32 J = 0; J < FMath::Min(3, Nd); ++J)
			{
				LaunchWaveFx(Look::FxNotes, Drummers[(VillageWaveRot + J * FMath::Max(1, Nd / 3)) % Nd], 0.7f, VillageTint, false);
			}
			++VillageWaveRot;
			if (Nd > 0 && Waves::ChorusBeat(N))
			{
				LaunchWaveFx(Look::FxNotes, Crowd, 1.3f * Waves::ChorusScale(Nd), VillageTint, true);
			}
		}
		if (State == EMatchState::Call && N >= CallFirst && N < CallFirst + 4)
		{
			const int32 Need = FMath::Min(Tune::CALL_NEED_KIDS, ActiveKids());
			const bool bTogether = bWithYou && Count >= Need;
			CallMarks[N - CallFirst] = bTogether ? 1 : -1;
			if (Hd)
			{
				FMemory::Memcpy(Hd->CallMarks, CallMarks, sizeof(CallMarks));
			}
			Serpent->Flinch = bTogether ? 1.0f : 0.0f;
			if (N == CallFirst + 3)
			{
				FinishCall();
			}
		}
	}
}

int32 ABakunawaGame::DryKids() const
{
	int32 C = 0;
	for (const AKid* K : Kids)
	{
		C += K->SwimT < 0.0f ? 1 : 0;
	}
	return C;
}

bool ABakunawaGame::BotsShouldHit(AKid* Kid) const
{
	if (bOver)
	{
		return false;
	}
	if (Mode == EPlayMode::Day)
	{
		// Ana and Ben drum along with you in the drum lesson; nobody else bangs in the day
		const bool bLesson = Day.Step == EStep::DrumAlong;
		if (Kid == Player)   // the story sim: hit where the step needs it
		{
			return bLesson || (Day.Step == EStep::Bell && AtBell(Kid)) || (Day.Step == EStep::PullBangka && FlatDist(Kid->GPos(), BangkaG()) <= Story::PULL_R)
				|| (Day.Step == EStep::Wake && Houses.IsValidIndex(WakeHouse) && FlatDist(Kid->GPos(), Houses[WakeHouse].Door) < Tune::WAKE_R)
				|| (Day.Step == EStep::Lamps && LampNear(Kid->GPos()) >= 0);
		}
		return bLesson && (Kids.IndexOfByKey(Kid) == 1 || Kids.IndexOfByKey(Kid) == 2);
	}
	// a bot bangs only at a rhythm spot: the door it is waking, the bell (where idle bots go), or THE CALL
	const FPlan* Plan = Claims.Find(Kid);
	if (State != EMatchState::Call && Plan && Plan->Type != EPlanType::House && Plan->Type != EPlanType::Idle && Plan->Type != EPlanType::Heal)
	{
		return false;
	}
	return SpotOf(Kid) != Rhythm::ESpot::None;
}

// ------------------------------------------------------------------ helpers

void ABakunawaGame::Banner(const FString& Text, const FLinearColor& Col, float Dur)
{
	if (ABakunawaHUD* H = Hud())
	{
		H->Banner(Text, Col, Dur);
	}
}

void ABakunawaGame::SplashAt(const FVector& PG)
{
	Dbg.Sea += 1;
	PlayAt(SSplash, PG, 2.0f);
}

void ABakunawaGame::PlayPot(AKid* Kid, float Pitch)
{
	if (Kid->bPlayer)
	{
		Play2D(SPot, -2.0f, Pitch);
	}
	else
	{
		PlayAt(SPot, Kid->GPos() + FVector(0, 1, 0), -5.0f, 12.0f, Pitch);
	}
}

void ABakunawaGame::SayOnce(const FString& Key, const FString& Text, const FLinearColor& Col, float Dur)
{
	if (!Said.Contains(Key))
	{
		Said.Add(Key);
		Banner(Text, Col, Dur);
	}
}

double ABakunawaGame::Interval(double From, double To) const
{
	return FMath::Lerp(From, To, FMath::Clamp(SinceRise / 150.0, 0.0, 1.0)) * FMath::FRandRange(0.85, 1.15);
}

// ------------------------------------------------------------------ main loop

void ABakunawaGame::Tick(float Dt)
{
	Super::Tick(Dt);
	const double RealDt = FPlatformTime::Seconds() - LastTickReal;
	LastTickReal = FPlatformTime::Seconds();
	if (RealDt > 0.0 && RealDt < 1.0)
	{
		++FpsN;
		FpsSum += RealDt;
		FpsWorst = FMath::Max(FpsWorst, RealDt);
	}
	// a story page at night, or the pause menu, holds the game still: no clock, so no drum beats pile up for after
	const bool bHold = ShouldHold(Mode, PageUp(), bPaused);
	HoldMatch(bHold);
	Clock = StepClock(Clock, Dt, bHold);
	if (!bHold)
	{
		StateT += Dt;
	}
	if (bPaused)
	{
		return;   // behind the pause menu everything stands still (the HUD and the menu still draw)
	}
	if (ABakunawaHUD* H = Hud())
	{
		H->TickStory(Dt);
	}
	if (Mode == EPlayMode::Menu)
	{
		// the menu: the sleeping village and the sky only (no drum, bots, serpent or match)
		UpdateVillagers(Dt);
		UpdateLook(Dt);
		TickMenu(Dt);
		Automation();
		if (!Sim.IsEmpty() && int32(Clock / 5.0) != int32((Clock - Dt) / 5.0))
		{
			LogFps();
		}
		return;
	}
	if (Mode == EPlayMode::Day)
	{
		// the day: Lolo's drum, the kids, the village asleep; no serpent, hazards or match
		UpdateBeat();
		ResolveBeats();
		TickFx();
		PlanT -= Dt;
		if (PlanT <= 0.0)
		{
			PlanT = 0.5;
			PlanStory();
		}
		BotQuickActions(Dt);
		UpdateSwimmerCalls();
		UpdateVillagers(Dt);
		TickDay(Dt);
		UpdateLook(Dt);
		Automation();
		if (!Sim.IsEmpty() && int32(Clock / 5.0) != int32((Clock - Dt) / 5.0))
		{
			LogFps();
		}
		return;
	}
	if (bHold)
	{
		UpdateLook(Dt);
		TickNight(Dt);
		Automation();
		return;
	}
	UpdateBeat();
	ResolveBeats();
	TickWaves(Dt);
	FxGallery();
	TickFx();
	TickAnimGallery();
	TickSerpentGallery(Dt);
	UpdateHazards(Dt);
	PlanT -= Dt;
	if (PlanT <= 0.0)
	{
		PlanT = 0.5;
		PlanBots();
	}
	BotQuickActions(Dt);
	UpdateSwimmerCalls();
	FreezeT -= Dt;
	if (FreezeT <= 0.0)
	{
		FreezeT = 0.25;
		UpdateFrozen();
	}
	UpdateVillagers(Dt);
	UpdateInjuries(Dt);
	RunState(Dt);
	UpdateLook(Dt);
	UpdateGuide();
	UpdateHudFeed();
	if (Mode == EPlayMode::Night)
	{
		TickNight(Dt);
	}
	Automation();
	if (!Sim.IsEmpty() && int32(Clock / 15.0) != int32((Clock - Dt) / 15.0))
	{
		SimLog();
	}
}

void ABakunawaGame::SimLog()
{
	int32 Lit = 0;
	for (const FTorch& T : Torches)
	{
		Lit += T.bLit ? 1 : 0;
	}
	int32 Sw = 0;
	for (const AKid* K : Kids)
	{
		Sw += K->SwimT >= 0.0f ? 1 : 0;
	}
	static const TCHAR* Names[] = { TEXT("WARMUP"), TEXT("RISE"), TEXT("BITE"), TEXT("CALL"), TEXT("SPIT"), TEXT("LOST") };
	UE_LOG(LogBakunawa, Display, TEXT("t=%3d %-6s moon_eaten=%.2f ibalik=%.2f awake=%2d banging=%2d frozen=%d torches=%d swimming=%d"),
		int32(Clock), Names[uint8(State)], Eaten, CallMeter, AwakeCount(), BangingCount(), FrozenCount(), Lit, Sw);
	LogFps();
}

void ABakunawaGame::LogFps()
{
	if (FApp::CanEverRender() && FpsN > 0)
	{
		UE_LOG(LogBakunawa, Display, TEXT("fps avg=%.0f low=%.0f (mode %d)"), FpsN / FpsSum, 1.0 / FpsWorst, int32(Mode));
	}
	FpsN = 0;
	FpsSum = 0.0;
	FpsWorst = 0.0;
}

void ABakunawaGame::UpdateVillagers(float Dt)
{
	if (UKidAnim* A = Drummer ? Cast<UKidAnim>(Drummer->GetAnimInstance()) : nullptr)
	{
		A->Drive.bCheer = State == EMatchState::Spit;
	}
	// the night village (2026-12-15): villagers drift between stand spots while the bite is on
	const bool bLive = Mode != EPlayMode::Day && Mode != EPlayMode::Menu && State == EMatchState::Bite;
	TArray<FVector> SpotPos;
	TArray<bool> SpotTaken;
	for (FVillager& V : Villagers)
	{
		const FHouse& H = Houses[V.House];
		switch (V.State)
		{
		case EVillagerState::Walking:
		{
			const FVector Target = V.Spot >= 0 ? Spots[V.Spot].Pos : H.Door + FVector(0, 0, -3);
			V.Pos = FMath::VInterpConstantTo(V.Pos, HouseKit::Detour(V.Pos, Target, 0.5f), Dt, 4.5f);   // round the houses
			Stats.DriftSecs += V.bDrifting ? Dt : 0.0f;
			if (FVector::Dist(V.Pos, Target) < 0.05)
			{
				V.State = EVillagerState::Banging;
				V.bDrifting = false;
				V.DriftT = Village::DriftDelay(FMath::FRand());
			}
			break;
		}
		case EVillagerState::Fleeing:
			V.Pos = FMath::VInterpConstantTo(V.Pos, HouseKit::Detour(V.Pos, H.Door, 0.5f), Dt, 7.0f);
			if (FVector::Dist(V.Pos, H.Door) < 0.05)
			{
				V.State = EVillagerState::Home;
				V.Node->SetVisibility(false, true);
			}
			break;
		case EVillagerState::Dodging:
			if (V.ReactT > 0.0f)
			{
				V.ReactT -= Dt;   // a moment before they see it
			}
			else
			{
				V.Pos = FMath::VInterpConstantTo(V.Pos, HouseKit::Detour(V.Pos, V.DodgeTo, 0.5f), Dt, Tune::DODGE_SPEED);
			}
			if (Clock > V.DodgeUntil + 0.4)
			{
				// the tail has landed and missed them: back to a spot near here
				SpotPos.Reset();
				SpotTaken.Reset();
				for (const FSpot& S : Spots)
				{
					SpotPos.Add(S.Pos);
					SpotTaken.Add(S.bTaken);
				}
				int32 Si = Village::PickSpot(SpotPos, SpotTaken, V.Pos, Tune::DRIFT_R, FMath::FRand());
				if (Si >= 0)
				{
					Spots[Si].bTaken = true;
				}
				else
				{
					Si = FreeSpot(V.Pos);
				}
				V.Spot = Si;
				V.State = EVillagerState::Walking;
			}
			break;
		case EVillagerState::Banging:
			Stats.DrumSecs += (bLive && !V.bFrozen) ? Dt : 0.0f;
			V.DriftT -= (bLive && !V.bFrozen) ? Dt : 0.0f;
			if (V.DriftT <= 0.0f)
			{
				SpotPos.Reset();
				SpotTaken.Reset();
				for (const FSpot& S : Spots)
				{
					SpotPos.Add(S.Pos);
					SpotTaken.Add(S.bTaken);
				}
				const int32 Si = Village::PickSpot(SpotPos, SpotTaken, V.Pos, Tune::DRIFT_R, FMath::FRand());
				V.DriftT = Village::DriftDelay(FMath::FRand());
				if (Si >= 0 && LitNear(Spots[Si].Pos))
				{
					if (V.Spot >= 0)
					{
						Spots[V.Spot].bTaken = false;
					}
					Spots[Si].bTaken = true;
					V.Spot = Si;
					V.State = EVillagerState::Walking;
					V.bDrifting = true;
				}
			}
			break;
		default:
			break;
		}
		V.Hop = MoveToward(V.Hop, 0.0f, Dt * 5.0f);
		V.Node->SetWorldLocation(G2U(V.Pos + FVector(0, 0.1 * V.Hop, 0)));   // a small hop: the spoon carries the bang now
		const bool bRun = V.State == EVillagerState::Fleeing || (V.State == EVillagerState::Dodging && V.ReactT <= 0.0f
			&& FlatDist(V.Pos, V.DodgeTo) > 0.1f);
		if (UKidAnim* A = V.Skel && V.Node->IsVisible() ? Cast<UKidAnim>(V.Skel->GetAnimInstance()) : nullptr)
		{
			FAnimDrive D;
			D.Speed = bRun ? 700.0f : (V.State == EVillagerState::Walking ? 450.0f : 0.0f);
			D.bCower = V.bFrozen || bRun || V.State == EVillagerState::Dodging;   // still: hide behind the pot; moving: arms up
			D.bHurt = V.State == EVillagerState::Injured;
			D.bCheer = State == EMatchState::Spit && V.State != EVillagerState::Injured;
			A->SetDrive(D);
		}
		if (V.State == EVillagerState::Banging)
		{
			V.Node->SetWorldRotation(FRotator(0, V.Sway * 7.0f * V.Hop, 0));   // face the sea, a little step on the beat
		}
		else if (V.State == EVillagerState::Walking || bRun)
		{
			const FVector Dest = V.State == EVillagerState::Dodging ? V.DodgeTo
				: (V.State == EVillagerState::Walking && V.Spot >= 0) ? Spots[V.Spot].Pos : H.Door;
			const FVector To = HouseKit::Detour(V.Pos, Dest, 0.5f) - V.Pos;   // face the way you walk
			if (To.Size() > 0.1)
			{
				V.Node->SetWorldRotation(FRotator(0, GYawToUYaw(FMath::Atan2(-To.X, -To.Z)), 0));
			}
		}
	}
}

void ABakunawaGame::RunState(float Dt)
{
	ABakunawaHUD* Hd = Hud();
	switch (State)
	{
	case EMatchState::Warmup:
		if (StateT > 6.0)
		{
			SayOnce(TEXT("w1"), TEXT("The village is asleep. When the Bakunawa rises, bang ON THE BEAT at the doors with Zzz!"),
				FLinearColor(1, 0.9f, 0.6f), 5.0f);
		}
		if (StateT >= Tune::WARMUP_TIME)
		{
			State = EMatchState::Rise;
			StateT = 0.0;
			Banner(TEXT("The Bakunawa rises! Wake the village, drum its life away, then lead THE CALL!"), FLinearColor(1.0f, 0.75f, 0.4f), 4.5f);
			NightTip(ETip::Rise);
		}
		break;
	case EMatchState::Rise:
	{
		const float U = FMath::Clamp(float(StateT / Tune::RISE_TIME), 0.0f, 1.0f);
		Serpent->Rise = U * U * (3.0f - 2.0f * U);
		Serpent->Presence = FMath::Min(1.0f, Serpent->Presence + Dt);
		if (StateT >= Tune::RISE_TIME)
		{
			State = EMatchState::Bite;
			StateT = 0.0;
			SlamTimer = 6.0;
			RoarTimer = 14.0;
			TongueTimer = 20.0;
		}
		break;
	}
	case EMatchState::Bite:
		SinceRise += Dt;
		Eaten = FMath::Min(1.0f, Eaten + float((Tune::BITE_BASE + Tune::BITE_RAMP * SinceRise) * Dt));
		Serpent->Jaw = 0.45f + 0.35f * FMath::Sin(Clock * 2.2);
		if (!bLate && SinceRise >= Tune::LATE_AT)
		{
			bLate = true;
			Beat.SetBpm(Tune::BPM_LATE);
			Banner(TEXT("The moon turns red... the drum speeds up!"), FLinearColor(1.0f, 0.5f, 0.4f));
		}
		SlamTimer -= Dt;
		RoarTimer -= Dt;
		TongueTimer -= Dt;
		if (SlamTimer <= 0.0)
		{
			Slam();
			SlamTimer = Interval(8.0, 5.0);
		}
		if (RoarTimer <= 0.0)
		{
			Roar();
			RoarTimer = Interval(16.0, 12.0);
		}
		if (TongueTimer <= 0.0)
		{
			Tongue();
			TongueTimer = Interval(13.0, 9.0);
		}
		if (CallMeter >= 1.0f)
		{
			StartCall();
		}
		break;
	case EMatchState::Call:
		Serpent->Jaw = 0.9f;
		break;
	case EMatchState::Spit:
		Eaten = FMath::Max(0.0f, Eaten - Dt * 0.6f);
		Serpent->Jaw = 1.0f;
		Serpent->Rise = FMath::Max(0.0f, 1.0f - FMath::Max(0.0f, float(StateT) - 1.5f) / 3.0f);
		Serpent->Presence = FMath::Max(0.0f, 1.0f - FMath::Max(0.0f, float(StateT) - 2.5f) / 2.0f);
		if (StateT > 5.0)
		{
			End(TEXT("THE MOON IS SAVED!"));
		}
		break;
	case EMatchState::Lost:
		Serpent->Jaw = 0.0f;
		Serpent->Rise = FMath::Max(0.0f, 1.0f - float(StateT) / 4.0f);
		if (StateT > 4.5)
		{
			End(TEXT("THE LAST MOON IS GONE"));
		}
		break;
	}

	if (!bOver && (State == EMatchState::Bite || State == EMatchState::Call) && Eaten >= 1.0f)
	{
		State = EMatchState::Lost;
		StateT = 0.0;
		if (Hd) Hd->bCallActive = false;
		ClearHazards();
		Banner(TEXT("The Bakunawa swallowed the last moon..."), FLinearColor(1.0f, 0.4f, 0.4f));
	}
	Stats.MaxEaten = FMath::Max(Stats.MaxEaten, Eaten);
	Stats.MaxAwake = FMath::Max(Stats.MaxAwake, AwakeCount());
}

void ABakunawaGame::StartCall()
{
	if (bHurtAtCall)
	{
		for (AKid* K : Kids)
		{
			if (K != Player && K->SwimT < 0.0f && !K->Hurt.bOn)
			{
				Village::Hurt(K->Hurt);
				UE_LOG(LogBakunawa, Display, TEXT("CHECK hurt %s as THE CALL starts: need %d of %d active"), *K->KidName,
					FMath::Min(Tune::CALL_NEED_KIDS, ActiveKids()), ActiveKids());
				break;
			}
		}
	}
	State = EMatchState::Call;
	StateT = 0.0;
	Stats.Calls += 1;
	ClearHazards();
	for (AKid* K : Kids)
	{
		if (K->SwimT >= 0.0f)
		{
			K->PullOut();
		}
	}
	CallFirst = Beat.NextN + 1;
	FMemory::Memzero(CallMarks, sizeof(CallMarks));
	if (ABakunawaHUD* H = Hud())
	{
		FMemory::Memzero(H->CallMarks, sizeof(H->CallMarks));
		H->CallIndex = -1;
		H->bCallActive = true;
	}
	if (!ShotDir.IsEmpty())
	{
		Capture(TEXT("shot_call_a.png"));
		CallShotBAt = Clock + Beat.Period * 3.2;
	}
	PlayAt(SGong, FVector(0, 6, -30), 4.0f, 40.0f);
	NightTip(ETip::Call);
	Banner(TEXT("THE CALL! YOU lead: hit the next 4 beats with your friends:  I-BA-LIK  ANG  BU-WAN!"), FLinearColor(1.0f, 0.85f, 0.4f), 4.0f);
}

void ABakunawaGame::FinishCall()
{
	int32 Ok = 0;
	for (int32 M : CallMarks)
	{
		Ok += M == 1 ? 1 : 0;
	}
	if (ABakunawaHUD* H = Hud())
	{
		H->bCallActive = false;
	}
	if (Ok >= 3)
	{
		State = EMatchState::Spit;
		for (AKid* K : Kids)
		{
			Fx(Look::FxLevelUp, K->GPos());
		}
		StateT = 0.0;
		Banner(TEXT("IBALIK ANG BUWAN! The Bakunawa spits out the moon!"), FLinearColor(1.0f, 0.9f, 0.5f), 5.0f);
		if (Mode == EPlayMode::Night)
		{
			BeginNightWin();
		}
	}
	else
	{
		State = EMatchState::Bite;
		StateT = 0.0;
		CallMeter = Tune::CALL_FAIL_KEEP;
		Banner(FString::Printf(TEXT("Not enough friends on the beat (%d/4)! Make more noise and try THE CALL again!"), Ok), FLinearColor(1.0f, 0.6f, 0.4f), 4.0f);
	}
}

void ABakunawaGame::End(const FString& Title)
{
	if (bOver)
	{
		return;
	}
	bOver = true;
	if (Mode == EPlayMode::Night && bNightWon)
	{
		// the chapter's ending carries on in TickNight: Lola's lines, the moon's spots, the unlock card
		if (ABakunawaHUD* H = Hud())
		{
			H->Prompt.Empty();
		}
		return;
	}
	if (Mode == EPlayMode::Night)
	{
		// a lost night: Lola's Lost page first, then the stats (TickNight calls EndScreen once it is turned)
		if (ABakunawaHUD* H = Hud())
		{
			H->Prompt.Empty();
		}
		PendingEnd = Title;
		Lines.Reset();
		Lines.Add(Story::NightLine(ETip::Lost, NightsLost), Clock);
		return;
	}
	EndScreen(Title);
}

void ABakunawaGame::EndScreen(const FString& Title)
{
	const int32 Mins = int32(SinceRise) / 60;
	const int32 Secs = int32(SinceRise) % 60;
	if (ABakunawaHUD* H = Hud())
	{
		H->Prompt.Empty();
		H->ShowEnd(Title, FString::Printf(
			TEXT("Eclipse lasted %d:%02d  ·  village awake at most %d / %d\nYou woke houses %d× · pulled friends out %d× · relit torches %d×\nYour hits: %d perfect · %d good · %d miss  ·  THE CALL tried %d×\n\n%s   ·   Esc = free the mouse"),
			Mins, Secs, Stats.MaxAwake, Villagers.Num(), Stats.Woke, Stats.Pulled, Stats.Relit, Stats.Perfect, Stats.Good, Stats.Miss, Stats.Calls,
			Mode == EPlayMode::Night ? TEXT("R = subukan ulit ang gabi · try the night again") : TEXT("R = play again")));
	}
	if (ABakunawaPlayerController* PC = Cast<ABakunawaPlayerController>(GetWorld()->GetFirstPlayerController()))
	{
		PC->ReleaseMouse();
	}
	if (!Sim.IsEmpty() && Mode == EPlayMode::Night)
	{
		// the story sim lost a night: Lola says try again, up to Story::MAX_NIGHTS
		NightsLost += 1;
		UE_LOG(LogBakunawa, Display, TEXT("story: night %d lost (%s, eclipse %d:%02d)"), NightsLost, *Title, Mins, Secs);
		if (Story::RetryNight(NightsLost))
		{
			Go(EPlayMode::Night, Story::RetryOptions(StoryDaySecs, NightsLost));
		}
		else
		{
			StoryResult(false);
		}
		return;
	}
	if (!Sim.IsEmpty())
	{
		const float Tot = FMath::Max(Share.Total, 1e-3f);
		const FString Line = FString::Printf(TEXT("SIM RESULT sim=%s %s time=%d:%02d max_eaten=%.2f max_awake=%d calls=%d style=%s waketarget=%d dbg={ \"grabbed\": %d, \"sea\": %d, \"scared\": %d, \"doused\": %d, \"slams\": %d, \"roars\": %d, \"tongues\": %d }")
			TEXT(" share={ \"player\": %.0f, \"friends\": %.0f, \"villagers\": %.0f, \"bell\": %.0f, \"player_at_bell\": %.0f }")
			TEXT(" life={ \"injured\": %d, \"healed_player\": %d, \"healed_friends\": %d, \"self\": %d, \"dodged\": %d, \"caught\": %d, \"max_hurt\": %.1f, \"drift\": %.1f }"),
			*Sim, *Title, Mins, Secs, Stats.MaxEaten, Stats.MaxAwake, Stats.Calls, *PlayerStyle, WakeTarget,
			Dbg.Grabbed, Dbg.Sea, Dbg.Scared, Dbg.Doused, Dbg.Slams, Dbg.Roars, Dbg.Tongues,
			100.0f * Share.Player / Tot, 100.0f * Share.Friends / Tot, 100.0f * Share.Villagers / Tot, 100.0f * Share.Bell / Tot,
			100.0f * Share.PlayerBell / FMath::Max(Share.Player, 1e-3f),
			Stats.Injured, Stats.HealedByPlayer, Stats.HealedByFriends, Stats.SelfHealed, Stats.Dodged, Stats.Caught, Stats.MaxHurtT,
			100.0f * Stats.DriftSecs / FMath::Max(Stats.DriftSecs + Stats.DrumSecs, 1e-3f));
		UE_LOG(LogBakunawa, Display, TEXT("%s"), *Line);
		if (!SimOut.IsEmpty())
		{
			FFileHelper::SaveStringToFile(Line + TEXT("\n"), *SimOut, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
				&IFileManager::Get(), FILEWRITE_Append);
		}
		if (!ShotDir.IsEmpty())
		{
			Shots.Empty();
			Shots.Add(Clock + 1.0);   // shot_end
		}
		QuitAt = Clock + (ShotDir.IsEmpty() ? 0.0 : 1.5);
	}
}

void ABakunawaGame::UpdateHudFeed()
{
	ABakunawaHUD* H = Hud();
	if (!H)
	{
		return;
	}
	H->Eaten = Eaten;
	H->CallMeter = CallMeter;
	const int32 Frozen = FrozenCount();
	FString InfoText = FString::Printf(TEXT("Village awake: %d / %d"), AwakeCount(), Villagers.Num());
	if (Frozen > 0)
	{
		InfoText += FString::Printf(TEXT("   ·   %d frozen in the dark!"), Frozen);
	}
	if (State == EMatchState::Bite || State == EMatchState::Call)
	{
		InfoText += FString::Printf(TEXT("\nEclipse %d:%02d"), int32(SinceRise) / 60, int32(SinceRise) % 60);
	}
	H->Info = InfoText;
	H->Awake = AwakeCount();
	H->AwakeOf = Villagers.Num();
	H->Frozen = Frozen;
	H->EclipseSec = State == EMatchState::Bite || State == EMatchState::Call ? float(SinceRise) : -1.0f;
	H->Corner = FString::Printf(TEXT("Timing offset %+d ms  ( [ / ] )\nEsc = free mouse · R = restart"), int32(UserOffsetMs));
	H->Prompt = PlayerPrompt();
}

FString ABakunawaGame::PlayerPrompt() const
{
	if (bOver)
	{
		return FString();
	}
	FPromptIn In;
	In.bSwimming = Player->SwimT >= 0.0f;
	In.SwimLeft = int32(FMath::CeilToFloat(Player->SwimLimit - Player->SwimT));
	In.bCall = State == EMatchState::Call;
	if (const AKid* Sw = SwimmerNear(Player))
	{
		In.Swimmer = Sw->KidName;
	}
	In.bTorch = UnlitTorchNear(Player->GPos()) >= 0;
	if (const FHouse* H = const_cast<ABakunawaGame*>(this)->HouseNear(Player->GPos()))
	{
		In.bDoor = true;
		In.Progress = int32(H->Progress);
		In.Need = int32(H->Need);
	}
	In.bBell = AtBell(Player);
	In.bWarmup = State == EMatchState::Warmup;
	if (const Village::FInjury* Hi = InjuryNear(Player->GPos(), Player))
	{
		In.bHeal = true;
		In.HealPips = Hi->Pips;
	}
	In.bGuided = Mode != EPlayMode::Day && (State == EMatchState::Rise || State == EMatchState::Bite);
	for (const FHouse& Hh : Houses)
	{
		if (Hh.State != EHouseState::Awake)
		{
			In.bAnyAsleep = true;
			In.bDoorTooSoon |= !WakeAllowed(Hh) && FlatDist(Player->GPos(), Hh.Door) < Tune::WAKE_R;
		}
	}
	return PromptText(In);
}

FString ABakunawaGame::PromptText(const FPromptIn& In)
{
	if (In.bSwimming)
	{
		return FString::Printf(TEXT("In the water! Swim to the edge to climb out — or a friend pulls you out (auto in %d s)"), In.SwimLeft);
	}
	if (In.bCall)
	{
		return TEXT("THE CALL — hit all 4 beats with your friends!");
	}
	if (!In.Swimmer.IsEmpty())
	{
		return FString::Printf(TEXT("CLICK / SPACE: pull %s out of the water!"), *In.Swimmer);
	}
	if (In.bTorch)
	{
		return TEXT("CLICK: relight the torch");
	}
	if (In.bHeal)
	{
		return FString::Printf(TEXT("Bang ON the beat to help them up  (%d/%d)"), In.HealPips, Tune::HEAL_HITS);
	}
	if (In.bDoor)
	{
		return FString::Printf(TEXT("Bang ON the beat to wake this house  (%d/%d)"), In.Progress, In.Need);
	}
	if (In.bBell)
	{
		return TEXT("The BELL: loud, and it slowly wakes nearby houses");
	}
	// the warmup: the doors are not rhythm spots until the Bakunawa rises (the bell already is)
	if (In.bWarmup && In.bDoorTooSoon)
	{
		return TEXT("Too early: this house wakes once the Bakunawa rises · the BELL rings now");
	}
	if (In.bWarmup)
	{
		return TEXT("Get ready! Wake the houses with Zzz once the Bakunawa rises · the BELL rings now");
	}
	if (In.bGuided)
	{
		return FString();   // the night tracker's objective says what to do (it said "find houses" under "go to the bell")
	}
	if (In.bAnyAsleep)
	{
		return TEXT("Find houses with Zzz · bang your pot on the beat at the door");
	}
	return TEXT("Everyone is awake! Ring the bell with the village · keep the torches lit");
}

// ------------------------------------------------------------------ debug automation

void ABakunawaGame::Automation()
{
	if (HurtFriendAt >= 0.0 && Clock >= HurtFriendAt)
	{
		HurtFriendAt = -1.0;
		for (AKid* K : Kids)
		{
			if (K != Player && K->SwimT < 0.0f)
			{
				CheckKid = K;
				Village::Hurt(K->Hurt);
				Stats.Injured += 1;
				UE_LOG(LogBakunawa, Display, TEXT("CHECK hurt %s at %.1f"), *K->KidName, Clock);
				if (bFlingHurt)
				{
					Grab(K);   // what a tongue does
					CheckAt = Clock + 0.5;
				}
				break;
			}
		}
	}
	if (CheckAt >= 0.0 && Clock >= CheckAt && CheckKid)
	{
		CheckAt = -1.0;
		UE_LOG(LogBakunawa, Display, TEXT("CHECK %s thrown: swimming=%d hurt_in_sea=%d"), *CheckKid->KidName,
			CheckKid->SwimT >= 0.0f ? 1 : 0, CheckKid->Hurt.bOn ? 1 : 0);
	}
	if (SwimAt >= 0.0 && Clock >= SwimAt && Player)
	{
		SwimAt = -1.0;
		Player->SwimLimit = 30.0f;
		Grab(Player);   // where a tongue would throw you (clear of the docks)
	}
	if (CallShotBAt >= 0.0 && Clock >= CallShotBAt)
	{
		CallShotBAt = -1.0;
		Capture(TEXT("shot_call_b.png"));
	}
	if (Shots.Num() > 0 && Clock >= Shots[0])
	{
		const double T = Shots[0];
		Shots.RemoveAt(0);
		// a story run reloads for the night and takes the same shot times again: its night shots get their own names
		const TCHAR* Pre = Sim == TEXT("story") && Mode == EPlayMode::Night ? TEXT("night_") : TEXT("");
		// whole seconds keep their old names; a fractional time adds its tenths (shot_013_5.png), or its hundredths
		// when it has them (shot_013_05.png, for effects frame by frame)
		const int32 Hundredths = FMath::RoundToInt32(T * 100.0) % 100;
		Capture(bOver ? FString(TEXT("shot_end.png")) : Hundredths == 0 ? FString::Printf(TEXT("%sshot_%03d.png"), Pre, int32(T))
			: Hundredths % 10 == 0 ? FString::Printf(TEXT("%sshot_%03d_%d.png"), Pre, int32(T), Hundredths / 10)
			: FString::Printf(TEXT("%sshot_%03d_%02d.png"), Pre, int32(T), Hundredths));
		if (Shots.Num() == 0 && !Sim.IsEmpty() && QuitAt < 0.0)
		{
			QuitAt = Clock + 0.5;
		}
	}
	if (QuitAt >= 0.0 && Clock >= QuitAt)
	{
		QuitAt = -1.0;
		FPlatformMisc::RequestExit(false, TEXT("Bakunawa sim done"));
	}
}

void ABakunawaGame::Capture(const FString& Name)
{
	if (ShotDir.IsEmpty())
	{
		return;
	}
	const FString Path = FPaths::Combine(ShotDir, Name);
	FScreenshotRequest::RequestScreenshot(Path, true, false);
	UE_LOG(LogBakunawa, Display, TEXT("saved %s"), *Path);
}

void ABakunawaGame::TickWaves(float Dt)
{
	// waves land WAVE_FLIGHT after their beat; one that lands after the eclipse's bite is over does nothing
	const bool bBite = State == EMatchState::Bite && !bOver;
	float Landed = 0.0f;
	bool bLoudLanded = false;   // one of yours among them: the full burst, else a small flash
	FVector LandFrom = FVector::ZeroVector;   // where it came from (yours if one is yours)
	for (int32 I = InFlight.Num() - 1; I >= 0; --I)
	{
		const Waves::FWave& W = InFlight[I];
		if (Clock < W.LandT)
		{
			continue;
		}
		const float Push = Waves::LandPush(W, bBite);
		if (Push > 0.0f)
		{
			Eaten = FMath::Max(0.0f, Eaten - Push);
			CallMeter = FMath::Min(1.0f, CallMeter + W.Call);
			Serpent->Flinch = FMath::Min(1.0f, Serpent->Flinch + W.Flinch);
			Landed += Push;
			const bool bYours = W.Source == Waves::ESource::Player;
			if (bYours || !bLoudLanded)
			{
				LandFrom = W.From;
			}
			bLoudLanded |= bYours;
		}
		InFlight.RemoveAt(I);
	}
	if (Landed > 0.0f && Serpent)
	{
		// the beat hits home: a burst of sound on the Bakunawa's head, as big as the push; the pack's explosion only
		// stands in without the sprites (beside them its fireball and dark smoke read as a smudge on the moon)
		if (!LaunchWaveHit(FMath::Clamp(Landed / 0.005f, 1.0f, 2.0f), bLoudLanded, LandFrom))
		{
			Fx(Look::FxImpact, Serpent->HeadG(), FMath::Clamp(Landed / 0.005f, 1.0f, 3.0f), 1.2f);   // 1-3 x the pack size
		}
		if (ABakunawaHUD* H = Hud())
		{
			H->PulseMoon(FMath::Clamp(Landed / 0.005f, 0.3f, 1.0f));   // the boss bar flashes with the hit
		}
	}
	TickWaveFx();
}
