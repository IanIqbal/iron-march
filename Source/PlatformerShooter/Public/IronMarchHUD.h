// Iron March - simple HUD drawn in code: health, weapon, scrap, messages, workbench menu.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "IronMarchHUD.generated.h"

class AKadeCharacter;
class AWorkbench;

/** Placeholder HUD using Canvas drawing (no widgets). A proper UMG HUD comes in Week 3. */
UCLASS()
class PLATFORMERSHOOTER_API AIronMarchHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

	/** Flashes a big message in the middle of the screen ("CHECKPOINT", "CLEAR THE AREA"). Callable from anywhere. */
	static void ShowToast(const UObject* WorldContext, const FString& Message, float Seconds = 2.f);

private:
	void DrawStatus(const AKadeCharacter* Kade);
	void DrawWorkbenchMenu(const AWorkbench* Bench);
	void DrawCenteredText(const FString& Text, float Y, const FLinearColor& Color, float Scale);

	FString ToastText;
	float ToastEndTime = 0.f;
};
