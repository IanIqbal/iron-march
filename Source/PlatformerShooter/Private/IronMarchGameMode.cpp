// Iron March - game mode.

#include "IronMarchGameMode.h"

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

void AIronMarchGameMode::RestartStage()
{
	// Week 1: reload the whole level. Week 2 replaces this with checkpoints.
	const FString LevelName = UGameplayStatics::GetCurrentLevelName(this, true);
	UGameplayStatics::OpenLevel(this, FName(*LevelName));
}
