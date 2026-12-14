// The title menu's world: the village asleep under the full moon, no kids, no drum, a camera swaying slowly over the
// roofs toward the moon. The HUD draws the menu itself (Chapter 0 plan, Task 2).
#include "BakunawaGame.h"
#include "BakunawaHUD.h"
#include "Kid.h"
#include "Menu.h"
#include "Progress.h"
#include "Shapes.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace
{
	// Godot metres: the camera sways around CAM over the village and keeps LOOK (the sea under the moon) in view
	const FVector CAM(0.0, 10.0, 22.0);
	const FVector LOOK(-75.0, 12.0, -120.0);
	constexpr float SWAY_X = 12.0f, SWAY_PERIOD = 80.0f;
}

void ABakunawaGame::BeginMenu()
{
	FString Pr;
	bMenuDone = FParse::Value(FCommandLine::Get(), TEXT("-progress="), Pr) ? Pr == TEXT("done") : Progress::ChapterDone();
	for (AKid* K : Kids)
	{
		K->SetActorHiddenInGame(true);
		K->SetActorEnableCollision(false);
		K->SetActorTickEnabled(false);
	}
	if (ShotView.IsEmpty())
	{
		FActorSpawnParameters P;
		P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		MenuCam = GetWorld()->SpawnActor<ACameraActor>(G2U(CAM), FRotator::ZeroRotator, P);
		MenuCam->GetCameraComponent()->SetFieldOfView(80.0f);
		MenuCam->GetCameraComponent()->bConstrainAspectRatio = false;
		if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
		{
			PC->SetViewTarget(MenuCam);
		}
	}
	TickMenu(0.0f);
}

void ABakunawaGame::TickMenu(float Dt)
{
	if (MenuCam)
	{
		const float A = 2.0f * PI * float(Clock) / SWAY_PERIOD;
		const FVector PosG = CAM + FVector(SWAY_X * FMath::Sin(A), 0.8f * FMath::Sin(A * 2.0f), 0.0);
		MenuCam->SetActorLocationAndRotation(G2U(PosG), (G2U(LOOK) - G2U(PosG)).Rotation());
	}
	if (ABakunawaHUD* H = Hud())
	{
		H->bMenu = true;
		H->MenuItems = Menu::Items(bMenuDone);
	}
	// checks: -menupick=N picks item N after 2 s, as a click would
	int32 AutoPick = -1;
	if (Clock > 2.0 && Clock - Dt <= 2.0 && FParse::Value(FCommandLine::Get(), TEXT("-menupick="), AutoPick))
	{
		MenuPick(AutoPick);
	}
	// a -sim=menu run without shots still ends
	if (!Sim.IsEmpty() && Shots.Num() == 0 && QuitAt < 0.0 && Clock > 8.0)
	{
		QuitAt = Clock + 0.5;
	}
}

void ABakunawaGame::MenuPick(int32 Index)
{
	const TArray<Menu::FItem> Items = Menu::Items(bMenuDone);
	if (Items.IsValidIndex(Index) && Items[Index].bEnabled && !Items[Index].bCard)
	{
		UE_LOG(LogBakunawa, Display, TEXT("menu: %s"), *Items[Index].Title);
		Go(Items[Index].Goes);
	}
}
