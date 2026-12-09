// Iron March - game mode.

#include "IronMarchGameMode.h"

#include "IronMarchGameInstance.h"
#include "IronMarchHUD.h"
#include "IronMarchPlayerController.h"
#include "KadeCharacter.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

AIronMarchGameMode::AIronMarchGameMode()
{
	DefaultPawnClass = AKadeCharacter::StaticClass();
	PlayerControllerClass = AIronMarchPlayerController::StaticClass();
	HUDClass = AIronMarchHUD::StaticClass();
}

void AIronMarchGameMode::OnPlayerDied()
{
	GetWorldTimerManager().SetTimer(RestartTimer, this, &AIronMarchGameMode::RestartStage, RestartDelay, false);
}

APawn* AIronMarchGameMode::SpawnDefaultPawnFor_Implementation(AController* NewPlayer, AActor* StartSpot)
{
	FTransform Respawn;
	const UIronMarchGameInstance* GameInstance = GetGameInstance<UIronMarchGameInstance>();
	if (GameInstance && GameInstance->GetRespawnTransform(this, Respawn))
	{
		return SpawnDefaultPawnAtTransform(NewPlayer, Respawn);
	}
	return Super::SpawnDefaultPawnFor_Implementation(NewPlayer, StartSpot);
}

void AIronMarchGameMode::RestartStage()
{
	// Reload the whole level: enemies, barrels and pickups reset. The GameInstance remembers the
	// last checkpoint and loadout, so Kade comes back there (see SpawnDefaultPawnFor).
	const FString LevelName = UGameplayStatics::GetCurrentLevelName(this, true);
	UGameplayStatics::OpenLevel(this, FName(*LevelName));
}
