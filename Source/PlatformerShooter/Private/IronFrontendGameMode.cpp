// Iron March - frontend game mode.

#include "IronFrontendGameMode.h"

#include "IronMarchHUD.h"
#include "IronMarchPlayerController.h"

AIronFrontendGameMode::AIronFrontendGameMode()
{
	DefaultPawnClass = nullptr; // menus only: nobody to control
	PlayerControllerClass = AIronMarchPlayerController::StaticClass();
	HUDClass = AIronMarchHUD::StaticClass();
}
