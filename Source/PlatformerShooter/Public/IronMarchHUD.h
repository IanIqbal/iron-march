// Iron March - simple HUD drawn in code: health, weapon, scrap, messages, workbench menu.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "IronMarchHUD.generated.h"

class AKadeCharacter;
class AWorkbench;
class AIronMarchPlayerController;

/**
 * Everything on screen is drawn here with Canvas (no widgets): the gameplay HUD, the boss bar,
 * and the menu screens the player controller has open (main menu, story panels, pause, game over).
 */
UCLASS()
class PLATFORMERSHOOTER_API AIronMarchHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

	/** Flashes a big message in the middle of the screen ("CHECKPOINT", "CLEAR THE AREA"). Callable from anywhere. */
	static void ShowToast(const UObject* WorldContext, const FString& Message, float Seconds = 2.f);

private:
	void DrawGameplay(const AKadeCharacter* Kade, bool bShowDeathText);
	void DrawStatus(const AKadeCharacter* Kade);
	void DrawBossBar();
	void DrawMainMenu(const AIronMarchPlayerController* PC);
	void DrawStory(const AIronMarchPlayerController* PC);
	void DrawOverlayMenu(const AIronMarchPlayerController* PC, const FString& Heading, const FLinearColor& HeadingColor);
	void DrawMenuOptions(const AIronMarchPlayerController* PC, float Top);
	void DrawWorkbenchMenu(const AWorkbench* Bench);
	void DrawCenteredText(const FString& Text, float Y, const FLinearColor& Color, float Scale);

	FString ToastText;
	float ToastEndTime = 0.f;
};
