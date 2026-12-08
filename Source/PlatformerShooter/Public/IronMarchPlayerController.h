// Iron March - player controller: mouse cursor and "mouse or controller?" detection.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "IronMarchPlayerController.generated.h"

UCLASS()
class PLATFORMERSHOOTER_API AIronMarchPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AIronMarchPlayerController();

	virtual void PlayerTick(float DeltaTime) override;

	/** True after the mouse moves, false after the controller sticks or buttons are used. */
	bool IsUsingMouseAim() const { return bUsingMouseAim; }

	/**
	 * Direction from Origin to the mouse cursor, on the play plane (Y = Origin.Y).
	 * Returns false if the cursor can't be found (e.g. it is outside the game window).
	 */
	bool GetMouseAimDirection(const FVector& Origin, FVector& OutDirection) const;

private:
	bool bUsingMouseAim = true;
};
