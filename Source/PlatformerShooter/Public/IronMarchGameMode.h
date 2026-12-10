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

	/** Called by Kade when he dies. Shows the game-over screen after a short pause. */
	void OnPlayerDied();

	/** Spawns Kade at the saved checkpoint instead of the PlayerStart, if one was reached in this level. */
	virtual APawn* SpawnDefaultPawnFor_Implementation(AController* NewPlayer, AActor* StartSpot) override;

	/** Seconds between Kade falling and the game-over screen. */
	UPROPERTY(EditDefaultsOnly, Category = "Iron March")
	float GameOverDelay = 1.5f;

protected:
	virtual void BeginPlay() override;

private:
	void ShowGameOver();

	FTimerHandle RestartTimer;
};
