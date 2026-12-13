// Spawns the match (ABakunawaGame). No default pawn: the game spawns the kids and possesses yours.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "BakunawaGameMode.generated.h"

UCLASS()
class ABakunawaGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ABakunawaGameMode();
	virtual void StartPlay() override;
	virtual void HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer) override;
};
