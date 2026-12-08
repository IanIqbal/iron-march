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

	/** Called by Kade when he dies. Restarts the stage after a short pause. */
	void OnPlayerDied();

	UPROPERTY(EditDefaultsOnly, Category = "Iron March")
	float RestartDelay = 2.5f;

private:
	void RestartStage();

	FTimerHandle RestartTimer;
};
