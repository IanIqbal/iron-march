// Iron March - game mode: which classes to use, and what happens when Kade dies.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "IronMarchGameMode.generated.h"

UCLASS()
class PLATFORMERSHOOTER_API AIronMarchGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AIronMarchGameMode();

	/** Called by Kade when he dies. Reloads the stage after a short pause; Kade comes back at the last checkpoint. */
	void OnPlayerDied();

	/** Spawns Kade at the saved checkpoint instead of the PlayerStart, if one was reached in this level. */
	virtual APawn* SpawnDefaultPawnFor_Implementation(AController* NewPlayer, AActor* StartSpot) override;

	UPROPERTY(EditDefaultsOnly, Category = "Iron March")
	float RestartDelay = 2.5f;

private:
	void RestartStage();

	FTimerHandle RestartTimer;
};
