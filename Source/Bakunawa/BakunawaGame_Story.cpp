// Chapter 0 "Ang Ikapitong Buwan": the day (Mode == Day). FStory (Story.h) decides the steps; this file builds Lola
// and the bangka, feeds the director what happened, moves the bots, sets the light and fills the HUD's story layer.
#include "BakunawaGame.h"
#include "BakunawaHUD.h"
#include "HouseKit.h"
#include "Kid.h"
#include "KidAnim.h"
#include "Look.h"
#include "Mannequin.h"
#include "Serpent.h"
#include "Shapes.h"
#include "Shore.h"
#include "Tune.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "Progress.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"

namespace
{
	const FLinearColor LOLA_TINT(0.42f, 0.2f, 0.36f);
}

void ABakunawaGame::BuildStoryProps()
{
	// the bangka: Chapter 0's boat, pulled up the beach in the morning; it lies at BANGKA_TO in every other mode
	if (UStaticMesh* M = Look::Get<UStaticMesh>(Look::Bangka))
	{
		Bangka = NewObject<UStaticMeshComponent>(this);
		Bangka->SetupAttachment(RootComponent);
		Bangka->SetStaticMesh(M);
		Bangka->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		const FBoxSphereBounds B = M->GetBounds();
		// the hull runs along the mesh's Y (its outriggers make X about as long): Y along the beach at yaw 0
		const float S = Story::BANGKA_HALF_LEN * 2.0f * 100.0f / FMath::Max(1.0f, 2.0f * float(B.BoxExtent.Y));
		Bangka->SetWorldScale3D(FVector(S));
		BangkaYaw = Story::BANGKA_YAW;
		BangkaLift = -float(B.Origin.Z - B.BoxExtent.Z) * S;
		Bangka->RegisterComponent();
		AddInstanceComponent(Bangka);
	}
	BangkaPulled = BangkaShown = Mode == EPlayMode::Day ? 0.0f : float(Story::PULLS_NEEDED);
	if (Bangka)
	{
		FVector P = G2U(BangkaG());
		P.Z += BangkaLift;
		Bangka->SetWorldLocationAndRotation(P, FRotator(0.0f, BangkaYaw, 0.0f));
	}
	// Lola: in the chapter only (the day and its night)
	if (Mode != EPlayMode::Day && Mode != EPlayMode::Night)
	{
		return;
	}
	LolaNode = NewObject<USceneComponent>(this);
	LolaNode->SetupAttachment(RootComponent);
	LolaNode->RegisterComponent();
	AddInstanceComponent(LolaNode);
	LolaSkel = NewObject<USkeletalMeshComponent>(this);
	LolaSkel->SetupAttachment(LolaNode);
	Mannequin::Dress(LolaSkel, true, 1.55f);
	LolaSkel->RegisterComponent();
	AddInstanceComponent(LolaSkel);
	Mannequin::Tint(LolaSkel, this, LOLA_TINT);
	LolaSkel->PlayAnimation(Mannequin::Idle(), true);
	const FVector At = Mode == EPlayMode::Day ? Story::LolaAt(Day.Step) : Story::LOLA_DRUM;
	LolaNode->SetWorldLocation(G2U(At));
	const int32 Li = AddLabel(TEXT("Lola"), FVector(0, 1.85, 0), FLinearColor(0.95f, 0.75f, 0.9f), 18, false, ELabelStyle::Name);
	Labels[Li].Follow = LolaNode;
}

FVector ABakunawaGame::BangkaG() const
{
	return FMath::Lerp(Story::BANGKA_FROM, Story::BANGKA_TO, BangkaShown / float(Story::PULLS_NEEDED));
}

bool ABakunawaGame::InputLocked() const
{
	if (PageUp())
	{
		return true;
	}
	if (Mode != EPlayMode::Day)
	{
		return false;
	}
	const EStep S = Day.Step;
	return S == EStep::MorningCard || S == EStep::AfternoonCard || S == EStep::DuskCard || S == EStep::Legend || S == EStep::Done;
}

bool ABakunawaGame::WakeAllowed(const FHouse& H) const
{
	if (Mode == EPlayMode::Day)
	{
		return Day.Step == EStep::Wake && Houses.IsValidIndex(WakeHouse) && &Houses[WakeHouse] == &H;
	}
	return State != EMatchState::Warmup;
}

void ABakunawaGame::BeginDay()
{
	// the serpent sleeps far out under the sea; the kids' plans come from the story, not the match
	Serpent->Rise = 0.0f;
	Serpent->Presence = 0.0f;
	for (AKid* K : Kids)
	{
		K->SwimLimit = Tune::SWIM_AUTO;
	}
	Day = FStory();
	int32 From = 0;   // checks: -storystep=N starts the day at step N (shots)
	if (FParse::Value(FCommandLine::Get(), TEXT("-storystep="), From) && From > 0 && From < int32(EStep::Done))
	{
		Day.Step = EStep(From);
		if (Day.Step > EStep::PullBangka)
		{
			BangkaPulled = BangkaShown = float(Story::PULLS_NEEDED);
			FVector P = G2U(BangkaG());
			P.Z += BangkaLift;
			if (Bangka) Bangka->SetWorldLocation(P);
		}
	}
	EnterStep(Day.Step);
	TimeOfDay = Story::Light(Day.Step);
}

void ABakunawaGame::EnterStep(EStep S)
{
	DayIn = FStoryIn();
	bMissSaid = false;
	Lines.Reset();
	for (const FLine& L : Story::Lines(S))
	{
		Lines.Add(L, Clock);
	}
	if (LolaNode)
	{
		LolaNode->SetWorldLocation(G2U(Story::LolaAt(S)));
	}
	AKid* Caloy = Kids.IsValidIndex(3) ? Kids[3] : nullptr;
	switch (S)
	{
	case EStep::Wake:
		WakeHouse = Story::WakeHouse();
		break;
	case EStep::Torch:
		// the wind blows the beach torch out; only you can light it again
		DayTorch = Story::DAY_TORCH;
		if (Torches.IsValidIndex(DayTorch) && Torches[DayTorch].bLit)
		{
			Douse(Torches[DayTorch]);
		}
		break;
	case EStep::PullCaloy:
		if (Caloy)
		{
			bCaloyIn = false;
			Caloy->bWaitForHelp = true;   // he cannot get out by himself: you pull him
			Claims.Remove(Caloy);
			Caloy->FlingTo(Story::CALOY_SEA);
		}
		break;
	case EStep::Shadow:
		// a long dark shape passes under the clear water
		if (ShadowSegs.Num() == 0)
		{
			UMaterialInstanceDynamic* Dark = Shapes::Unlit(this, FLinearColor(0.01f, 0.015f, 0.02f), 1.0f);
			for (int32 I = 0; I < Story::SHADOW_SEGS; ++I)
			{
				const float R = I == 0 ? 1.3f : FMath::Lerp(1.1f, 0.45f, I / float(Story::SHADOW_SEGS - 1));
				UStaticMeshComponent* C = Shapes::Ball(this, RootComponent, R, Story::ShadowSeg(0.0f, I), Dark);
				C->SetWorldScale3D(C->GetComponentScale() * FVector(1.6, 1.0, 0.35));   // long, flat
				C->SetCastShadow(false);
				ShadowSegs.Add(C);
			}
		}
		break;
	case EStep::DuskCard:
		for (UStaticMeshComponent* C : ShadowSegs)
		{
			C->SetVisibility(false);
		}
		break;
	case EStep::Lamps:
		// the sunset: light the door lanterns near the drum, one good hit on the beat beside each
		DayLamps.Reset();
		for (int32 Hi : Story::LampHouses())
		{
			FDayLamp Lp;
			Lp.House = Hi;
			Lp.Pos = HouseKit::LanternAt(Hi);
			Lp.Label = AddLabel(TEXT("LAMP"), Lp.Pos + FVector(0, 2.75, 0), FLinearColor(1.0f, 0.8f, 0.4f), 110, true, ELabelStyle::Place);
			DayLamps.Add(Lp);
		}
		break;
	default:
		break;
	}
	for (FHouse& H : Houses)
	{
		HouseLabel(H);   // the door rings follow which door can be woken now
	}
	UE_LOG(LogBakunawa, Display, TEXT("story: step %d at t=%.1f"), int32(S), Clock);
	PlanStory();
}

void ABakunawaGame::PlanStory()
{
	const EStep S = Day.Step;
	const bool bShore = S == EStep::Shadow || S == EStep::DuskCard;
	if (Player->bAuto && Player->SwimT < 0.0f)
	{
		// the story sim: walk to where the step happens
		FVector Pos = Player->GPos();
		switch (S)
		{
		case EStep::FindLola: case EStep::TakePot: Pos = Story::LolaAt(S) + FVector(1.4, 0, -0.6); break;
		case EStep::PullBangka: Pos = BangkaG() + FVector(0.8, 0, Story::BANGKA_HALF_W + 0.55f); break;   // past the outrigger
		case EStep::DrumAlong: Pos = FVector(0.0, 0, 7.0); break;
		case EStep::Bell: Pos = Tune::BELL_POS + FVector(0.0, 0, 1.6); break;   // in the bell's reach, village side
		case EStep::Wake: if (Houses.IsValidIndex(WakeHouse)) Pos = Houses[WakeHouse].Door; break;
		case EStep::Torch: if (Torches.IsValidIndex(DayTorch)) Pos = Torches[DayTorch].Pos + FVector(0, 0, 1.0); break;
		case EStep::PullCaloy: Pos = FVector(Story::CALOY_SEA.X, 0, Shore::LipEdge(Story::CALOY_SEA.X) + 0.4f); break;
		case EStep::Shadow: Pos = FVector(1.0, 0, 0.8); break;
		case EStep::Lamps:
			if (const int32 Li = NextLamp(Pos); Li >= 0) Pos = DayLamps[Li].Pos + FVector(0, 0, -1.0);   // the street side
			break;
		default: break;
		}
		FPlan Plan;
		Plan.Type = EPlanType::Idle;
		Plan.Pos = Pos;
		Claims.Add(Player, Plan);
	}
	for (int32 I = 1; I < Kids.Num(); ++I)
	{
		AKid* K = Kids[I];
		if (K->SwimT >= 0.0f)
		{
			Claims.Remove(K);
			continue;
		}
		FVector Pos;
		switch (I)
		{
		case 1: Pos = bShore ? FVector(-4.5, 0, 0.6) : Story::ANA_DRUM; break;    // Ana
		case 2: Pos = bShore ? FVector(4.5, 0, 0.6) : Story::BEN_DRUM; break;     // Ben
		default: Pos = bShore ? FVector(6.5, 0, 0.6) : FVector(3.4, 0, 1.2); break;   // Caloy, by the middle dock
		}
		FPlan Plan;
		Plan.Type = EPlanType::Idle;
		Plan.Pos = Pos;
		Claims.Add(K, Plan);
	}
}

int32 ABakunawaGame::LampNear(const FVector& P) const
{
	int32 Best = -1;
	float Bd = Story::LAMP_R;
	for (int32 I = 0; I < DayLamps.Num(); ++I)
	{
		const float D = FlatDist(P, DayLamps[I].Pos);
		if (!DayLamps[I].bLit && D <= Bd)
		{
			Best = I;
			Bd = D;
		}
	}
	return Best;
}

int32 ABakunawaGame::NextLamp(const FVector& P) const
{
	int32 Best = -1;
	float Bd = TNumericLimits<float>::Max();
	for (int32 I = 0; I < DayLamps.Num(); ++I)
	{
		const float D = FlatDist(P, DayLamps[I].Pos);
		if (!DayLamps[I].bLit && D < Bd)
		{
			Best = I;
			Bd = D;
		}
	}
	return Best;
}

bool ABakunawaGame::StoryLamp(AKid* Kid, double T)
{
	if (Mode != EPlayMode::Day || Day.Step != EStep::Lamps || Kid != Player)
	{
		return false;
	}
	const int32 Li = LampNear(Kid->GPos());
	if (Li < 0)
	{
		return false;
	}
	const FJudge J = JudgeHit(Beat, T);
	Kid->PlayPot();
	ABakunawaHUD* H = Hud();
	if (H)
	{
		H->LaneHit(J.Beat, J.Quality);
	}
	if (H && !Kid->bAuto)
	{
		H->Judge(FString::Printf(TEXT("%s  %+d ms"), *J.Word, int32(J.Offset * 1000.0)), J.Color);
	}
	if (J.Quality > 0.0f)
	{
		FDayLamp& Lp = DayLamps[Li];
		Lp.bLit = true;
		Labels[Lp.Label].bVisible = false;
		if (Houses.IsValidIndex(Lp.House))
		{
			Houses[Lp.House].bLamp = true;
			LanternOn(Houses[Lp.House]);
		}
		Fx(Look::FxLevelUp, Lp.Pos + FVector(0, 1.6, 0), 0.45f);   // a small sparkle: full size filled the screen
		DayIn.Lamps += 1;
		if (H) H->Pop(TEXT("ILAW! · LIGHT!"), FLinearColor(1.0f, 0.8f, 0.4f));
		if (DayIn.Lamps >= Story::LAMPS_NEEDED)
		{
			Lines.SayNow(Story::LampsLitLine());
		}
		PlanStory();   // the story sim walks on to the next lamp
	}
	else
	{
		Kid->LockUntil = Clock + Beat.Period * 0.5;
		if (!bMissSaid && Lines.SayNow(Story::MissLine()))
		{
			bMissSaid = true;
		}
	}
	return true;
}

bool ABakunawaGame::StoryPull(AKid* Kid, double T)
{
	if (Mode != EPlayMode::Day || Day.Step != EStep::PullBangka || Kid != Player || FlatDist(Kid->GPos(), BangkaG()) > Story::PULL_R)
	{
		return false;
	}
	const FJudge J = JudgeHit(Beat, T);
	Kid->PlayPot();
	ABakunawaHUD* H = Hud();
	if (H)
	{
		H->LaneHit(J.Beat, J.Quality);
	}
	if (H && !Kid->bAuto)
	{
		H->Judge(FString::Printf(TEXT("%s  %+d ms"), *J.Word, int32(J.Offset * 1000.0)), J.Color);
	}
	if (J.Quality > 0.0f)
	{
		DayIn.Pulls += 1;
		BangkaPulled = FMath::Min(float(Story::PULLS_NEEDED), BangkaPulled + 1.0f);
		if (H) H->Pop(TEXT("HILA! · PULL!"), FLinearColor(1.0f, 0.85f, 0.45f));
	}
	else
	{
		Kid->LockUntil = Clock + Beat.Period * 0.5;
		if (!bMissSaid && Lines.SayNow(Story::MissLine()))
		{
			bMissSaid = true;
		}
	}
	return true;
}

void ABakunawaGame::TickDay(float Dt)
{
	// Lola's lines first: a step waits while one of its pages is up or still to come
	TickLines(Dt);
	// what happened
	DayIn.PlayerG = Player->GPos();
	DayIn.bWoke = Houses.IsValidIndex(WakeHouse) && Houses[WakeHouse].State == EHouseState::Awake;
	DayIn.bRelit = Torches.IsValidIndex(DayTorch) && Torches[DayTorch].bLit;
	if (AKid* Caloy = Kids.IsValidIndex(3) ? Kids[3] : nullptr; Caloy && Day.Step == EStep::PullCaloy)
	{
		bCaloyIn |= Caloy->SwimT >= 0.0f;
		DayIn.bPulled = bCaloyIn && Caloy->SwimT < 0.0f;
		if (DayIn.bPulled)
		{
			Caloy->bWaitForHelp = false;
		}
	}
	// the story sim skips the legend after 2 s (once a shot run has taken its shots)
	if (!Sim.IsEmpty() && Shots.Num() == 0 && Day.Step == EStep::Legend && Day.StepT > 2.0f && Lines.PagesLeft())
	{
		Lines.Reset();
	}
	DayIn.bPagesRead = !Lines.PagesLeft();
	if (Day.Tick(Dt, DayIn))
	{
		EnterStep(Day.Step);
		if (Day.Step == EStep::Done)
		{
			Go(EPlayMode::Night, FString::Printf(TEXT("day=%.1f"), Clock));
			return;
		}
	}
	TimeOfDay = Story::Light(Day.Step);
	// the sunset deepens a little with each lamp lit (UpdateLook blends the dusk toward night by this)
	SunsetShown = FMath::FInterpTo(SunsetShown, Day.Step == EStep::Lamps ? Story::SunsetK(DayIn.Lamps) : 0.0f, Dt, 0.7f);
	// Lola faces you
	if (LolaNode)
	{
		// she watches you; during the shadow, she watches it (Ana, Ben and Caloy face the sea when idle)
		const FVector Look = Day.Step == EStep::Shadow ? Story::ShadowSeg(Day.StepT, 0) : Player->GPos();
		const FVector D = Look - Story::LolaAt(Day.Step);
		const float Want = FMath::RadiansToDegrees(FMath::Atan2(D.X, -D.Z));   // Godot heading -> Unreal yaw
		const FRotator R = LolaNode->GetComponentRotation();
		LolaNode->SetWorldRotation(FRotator(0.0f, FMath::FixedTurn(R.Yaw, Want, 240.0f * Dt), 0.0f));
	}
	// the shadow under the water
	if (Day.Step == EStep::Shadow)
	{
		for (int32 I = 0; I < ShadowSegs.Num(); ++I)
		{
			ShadowSegs[I]->SetWorldLocation(G2U(Story::ShadowSeg(Day.StepT, I)));
		}
	}
	// the bangka slides to where it has been pulled
	if (Bangka && BangkaShown < BangkaPulled)
	{
		BangkaShown = FMath::Min(BangkaPulled, BangkaShown + Dt * 2.5f);
		FVector P = G2U(BangkaG());
		P.Z += BangkaLift;
		Bangka->SetWorldLocation(P);
	}
	DayHud();
}

void ABakunawaGame::DayHud()
{
	ABakunawaHUD* H = Hud();
	if (!H)
	{
		return;
	}
	const EStep S = Day.Step;
	H->bStory = true;
	H->Eaten = 0.0f;
	H->CallMeter = 0.0f;
	H->Info.Empty();
	H->Awake = -1;
	H->EclipseSec = -1.0f;
	H->Objective = Story::Objective(S);
	H->Corner = FString::Printf(TEXT("Timing offset %+d ms  ( [ / ] )\nEsc = free mouse"), int32(UserOffsetMs));
	H->bMarker = true;
	H->bMarkerReach = false;
	H->MarkerLabel.Empty();
	switch (S)
	{
	case EStep::FindLola: case EStep::TakePot: H->MarkerG = Story::LolaAt(S); H->MarkerLabel = TEXT("Lola"); break;
	case EStep::PullBangka: H->MarkerG = BangkaG(); H->MarkerLabel = TEXT("Bangka"); break;
	case EStep::Bell: H->MarkerG = Tune::BELL_POS; H->MarkerLabel = TEXT("Kampana"); break;
	case EStep::Wake:
		H->bMarker = Houses.IsValidIndex(WakeHouse);
		H->MarkerG = H->bMarker ? Houses[WakeHouse].Door : FVector::ZeroVector;
		H->MarkerLabel = TEXT("Bahay");   // the main marker's plate names it (as the night guide does)
		break;
	case EStep::Torch:
		H->bMarker = Torches.IsValidIndex(DayTorch);
		H->MarkerG = H->bMarker ? Torches[DayTorch].Pos : FVector::ZeroVector;
		H->MarkerLabel = TEXT("Sulo");
		break;
	case EStep::PullCaloy:
		H->MarkerG = Kids.IsValidIndex(3) ? Kids[3]->GPos() : FVector::ZeroVector;
		H->MarkerLabel = TEXT("Caloy");
		H->bMarkerReach = Kids.IsValidIndex(3) && Player->SwimT < 0.0f && SwimmerNear(Player) == Kids[3];
		break;
	case EStep::Shadow:
		H->MarkerG = Story::ShadowSeg(Day.StepT, 0);
		H->MarkerLabel = TEXT("?");
		break;
	case EStep::Lamps:
	{
		const int32 Li = NextLamp(Player->GPos());
		H->bMarker = Li >= 0;
		H->MarkerG = Li >= 0 ? DayLamps[Li].Pos + FVector(0, 2.2, 0) : FVector::ZeroVector;
		H->MarkerLabel = TEXT("Ilaw");
		H->bMarkerReach = LampNear(Player->GPos()) >= 0;
		break;
	}
	default: H->bMarker = false; break;
	}
	// what a click does here
	FString Prompt;
	if (Player->SwimT >= 0.0f)
	{
		Prompt = TEXT("Nasa tubig ka! Lumangoy sa gilid · In the water! Swim to the edge");
	}
	else if (S == EStep::PullBangka && FlatDist(Player->GPos(), BangkaG()) <= Story::PULL_R)
	{
		Prompt = TEXT("CLICK / J sa kumpas: hila! · on the beat: pull!");
	}
	else if (const AKid* Sw = SwimmerNear(Player))
	{
		Prompt = FString::Printf(TEXT("CLICK / SPACE: hilahin si %s · pull %s out"), *Sw->KidName, *Sw->KidName);
	}
	else if (UnlitTorchNear(Player->GPos()) >= 0)
	{
		Prompt = TEXT("CLICK: sindihan ang sulo · relight the torch");
	}
	else if (S == EStep::Wake && Houses.IsValidIndex(WakeHouse) && HouseNear(Player->GPos()) == &Houses[WakeHouse])
	{
		Prompt = FString::Printf(TEXT("Pumalo sa kumpas · Bang ON the beat  (%d/%d)"), int32(Houses[WakeHouse].Progress), int32(Houses[WakeHouse].Need));
	}
	else if (S == EStep::Bell && AtBell(Player))
	{
		Prompt = FString::Printf(TEXT("Patunugin sa kumpas · Ring ON the beat  (%d/%d)"), DayIn.BellHits, Story::BELL_HITS_NEEDED);
	}
	else if (S == EStep::Lamps && LampNear(Player->GPos()) >= 0)
	{
		Prompt = FString::Printf(TEXT("CLICK / J sa kumpas: sindihan ang ilaw · on the beat: light the lamp  (%d/%d)"), DayIn.Lamps, Story::LAMPS_NEEDED);
	}
	H->Prompt = Prompt;
}

// ---------------------------------------------------------------- the night

void ABakunawaGame::NightTip(ETip T)
{
	if (Mode == EPlayMode::Night && Tips.First(T))
	{
		Lines.Add(Story::NightLine(T, NightsLost), Clock);
	}
}

void ABakunawaGame::BeginNightWin()
{
	bNightWon = true;
	WonAt = Clock;
	Lines.Reset();   // Lola's win lines, not a tip, follow the spit (the pages wait for the moon's spots)
	Lines.Add(Story::Tip(ETip::Win1), Clock);
	Lines.Add(Story::Tip(ETip::Win2), Clock);
	Lines.Add(Story::Tip(ETip::Win3), Clock);
	// the camera, where it is now, tilts up to the moon as it is spat out
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (PC && PC->PlayerCameraManager && Moon)
	{
		const FVector At = PC->PlayerCameraManager->GetCameraLocation();
		EndFrom = PC->PlayerCameraManager->GetCameraRotation();
		EndTo = (Moon->GetComponentLocation() - At).Rotation();
		EndCam = GetWorld()->SpawnActor<ACameraActor>(At, EndFrom);
		if (EndCam)
		{
			EndCam->GetCameraComponent()->SetFieldOfView(PC->PlayerCameraManager->GetFOVAngle());
			PC->SetViewTarget(EndCam);
		}
	}
	UE_LOG(LogBakunawa, Display, TEXT("story: the moon is spat out at t=%.1f"), Clock);
}

void ABakunawaGame::TickNight(float Dt)
{
	ABakunawaHUD* H = Hud();
	TickLines(Dt);
	if (!PendingEnd.IsEmpty() && !Lines.PagesLeft())
	{
		// the Lost page was turned: now the night's stats (or the story sim's next night)
		const FString Title = PendingEnd;
		PendingEnd.Empty();
		EndScreen(Title);
	}
	if (!bNightWon)
	{
		return;
	}
	const float T = float(Clock - WonAt);
	if (EndCam)
	{
		EndCam->SetActorRotation(FQuat::Slerp(EndFrom.Quaternion(), EndTo.Quaternion(), Story::TiltAt(T)).Rotator());
	}
	MoonMat->SetScalarParameterValue(TEXT("Spots"), Story::SpotsAt(T));
	if (!ShotDir.IsEmpty())
	{
		// shot runs: the ending's moments come at different times each night, so take them here
		const double Times[3] = { WonAt + 1.5, WonAt + 7.0, bUnlockShown ? UnlockAt + 1.0 : 1.0e12 };
		const TCHAR* Names[3] = { TEXT("shot_end_tilt.png"), TEXT("shot_end_spots.png"), TEXT("shot_end_unlock.png") };
		for (int32 I = 0; I < 3; ++I)
		{
			if (!(EndShots & (1u << I)) && Clock >= Times[I])
			{
				EndShots |= 1u << I;
				Capture(Names[I]);
			}
		}
	}
	if (!bUnlockShown && bOver && !Lines.Busy() && H)
	{
		bUnlockShown = true;
		UnlockAt = Clock;
		Progress::SetChapterDone(true, Progress::SlotFor(Sim));
		H->ShowCard(TEXT("Bantay Buwan — bukas na!"), TEXT("Bantay Buwan unlocked  ·  Enter / click = menu"),
			Story::UNLOCK_CARD_SECS);
		UE_LOG(LogBakunawa, Display, TEXT("story: chapter done at t=%.1f"), Clock);
	}
	if (bUnlockShown && !Sim.IsEmpty() && QuitAt <= 0.0 && Clock - UnlockAt >= Story::UNLOCK_SIM_SECS)
	{
		// a story sim does not go to the menu (it would start the day again): it reports and quits
		StoryResult(true);
	}
}

// ---------------------------------------------------------------- Lola's lines (Dialogue.h)

void ABakunawaGame::HoldMatch(bool bHold)
{
	if (bHold == bHeld)
	{
		return;
	}
	bHeld = bHold;
	const float Dilation = bHold ? 0.0f : 1.0f;
	if (Serpent)
	{
		Serpent->CustomTimeDilation = Dilation;
	}
	for (AKid* K : Kids)
	{
		if (K)
		{
			K->CustomTimeDilation = Dilation;
		}
	}
	UE_LOG(LogBakunawa, Display, TEXT("story: hold %d (eaten %.3f, state t %.2f)"), bHold ? 1 : 0, Eaten, StateT);
}

bool ABakunawaGame::AutoTurnPages() const
{
	return !Sim.IsEmpty() || !FApp::CanEverRender();
}

void ABakunawaGame::TurnPage()
{
	if (PageUp())
	{
		Lines.Turn();
		UE_LOG(LogBakunawa, Display, TEXT("story: page turned at t=%.1f"), Clock);
	}
}

void ABakunawaGame::TickLines(float Dt)
{
	if (Lines.Tick(Dt, Clock, AutoTurnPages()))
	{
		UE_LOG(LogBakunawa, Display, TEXT("story: page %s at t=%.1f"), Story::PicName(Lines.Shown.Line.Pic), Clock);
	}
	if (ABakunawaHUD* H = Hud())
	{
		H->Shown = Lines.Shown;
	}
	ShootPages();
}

void ABakunawaGame::ShootPages()
{
	const int32 Pic = int32(Lines.Shown.Line.Pic);
	if (ShotDir.IsEmpty() || !Lines.Shown.bPage || Lines.Shown.T < 1.0f || Pic <= 0 || Pic >= 32 || (ShotPics & (1u << Pic)))
	{
		return;
	}
	ShotPics |= 1u << Pic;
	Capture(FString::Printf(TEXT("page_%s.png"), Story::PicName(Lines.Shown.Line.Pic)));
}

void ABakunawaGame::StoryResult(bool bDone)
{
	const FString Line = FString::Printf(TEXT("SIM RESULT sim=%s %s"), *Sim,
		*Story::SimResult(bDone, StoryDaySecs, NightsLost + (bDone ? 1 : 0)));
	UE_LOG(LogBakunawa, Display, TEXT("%s"), *Line);
	if (!SimOut.IsEmpty())
	{
		FFileHelper::SaveStringToFile(Line + TEXT("\n"), *SimOut, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
			&IFileManager::Get(), FILEWRITE_Append);
	}
	QuitAt = Clock + 0.1;
}
