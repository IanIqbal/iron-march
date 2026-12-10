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

void AIronMarchGameMode::BeginPlay()
{
	Super::BeginPlay();

	// Remember which stage is being played, for "Continue" on the main menu.
	if (UIronMarchGameInstance* GameInstance = GetGameInstance<UIronMarchGameInstance>())
	{
		GameInstance->SetCurrentStage(UGameplayStatics::GetCurrentLevelName(this, true));
	}
}

void AIronMarchGameMode::OnPlayerDied()
{
	GetWorldTimerManager().SetTimer(RestartTimer, this, &AIronMarchGameMode::ShowGameOver, GameOverDelay, false);
}

void AIronMarchGameMode::ShowGameOver()
{
	// "Continue from checkpoint" reloads the level; the GameInstance remembers the checkpoint and loadout,
	// so Kade comes back there (see SpawnDefaultPawnFor).
	if (AIronMarchPlayerController* PC = Cast<AIronMarchPlayerController>(UGameplayStatics::GetPlayerController(this, 0)))
	{
		PC->ShowGameOver();
	}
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
