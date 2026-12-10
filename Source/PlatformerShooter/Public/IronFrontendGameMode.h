// Iron March - game mode for the frontend level: main menu and story panels, no Kade.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "IronFrontendGameMode.generated.h"

/**
 * Used only by L_Frontend. It spawns no pawn; the player controller sees this game mode
 * and opens the main menu (or the queued story panels) instead of gameplay.
 */
UCLASS()
class PLATFORMERSHOOTER_API AIronFrontendGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AIronFrontendGameMode();
};
