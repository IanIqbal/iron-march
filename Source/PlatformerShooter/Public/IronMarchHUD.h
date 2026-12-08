// Iron March - simple HUD drawn in code: health, ammo, grenades, aim line.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "IronMarchHUD.generated.h"

/** Placeholder HUD using Canvas drawing (no widgets). A proper UMG HUD comes in Week 3. */
UCLASS()
class PLATFORMERSHOOTER_API AIronMarchHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

private:
	void DrawCenteredText(const FString& Text, float Y, const FLinearColor& Color, float Scale);
};
