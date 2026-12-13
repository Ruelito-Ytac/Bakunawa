#include "BakunawaGameMode.h"
#include "BakunawaGame.h"
#include "BakunawaHUD.h"
#include "BakunawaPlayerController.h"
#include "Engine/World.h"

ABakunawaGameMode::ABakunawaGameMode()
{
	DefaultPawnClass = nullptr;
	PlayerControllerClass = ABakunawaPlayerController::StaticClass();
	HUDClass = ABakunawaHUD::StaticClass();
}

void ABakunawaGameMode::HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer)
{
	// no RestartPlayer: ABakunawaGame possesses the player's kid when it spawns it
}

void ABakunawaGameMode::StartPlay()
{
	Super::StartPlay();
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	GetWorld()->SpawnActor<ABakunawaGame>(FVector::ZeroVector, FRotator::ZeroRotator, P);
}
