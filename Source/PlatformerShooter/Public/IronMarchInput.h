// Iron March - every input action and key binding, built in code.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "IronMarchInput.generated.h"

class UInputAction;
class UInputMappingContext;

/**
 * Creates the Enhanced Input actions and the mapping context (which key does what).
 * Doing this in C++ keeps all controls readable in one place instead of in a dozen assets.
 *
 *   Action     Keyboard / mouse          Controller
 *   ---------  ------------------------  -------------------------
 *   Move       A / D  (W / S aim up/down) Left stick
 *   Aim        mouse cursor               Right stick
 *   Jump       Space                      A / Cross
 *   Crouch     C / Left Ctrl (hold)       B / Circle (hold)
 *   Fire       Left mouse / J (hold)      Right trigger (hold)
 *   Grenade    G / Right mouse            Right bumper
 *   Reload     R                          X / Square
 *   AimLock    Left Shift (hold)          Left trigger (hold)
 */
UCLASS()
class PLATFORMERSHOOTER_API UIronMarchInput : public UObject
{
	GENERATED_BODY()

public:
	/** Creates all actions and key mappings. Call once. */
	void Build();

	UPROPERTY() TObjectPtr<UInputMappingContext> Context;

	UPROPERTY() TObjectPtr<UInputAction> Move;    // 2D: X = left/right, Y = up/down
	UPROPERTY() TObjectPtr<UInputAction> Aim;     // 2D: right stick
	UPROPERTY() TObjectPtr<UInputAction> Jump;
	UPROPERTY() TObjectPtr<UInputAction> Crouch;
	UPROPERTY() TObjectPtr<UInputAction> Fire;
	UPROPERTY() TObjectPtr<UInputAction> Grenade;
	UPROPERTY() TObjectPtr<UInputAction> Reload;
	UPROPERTY() TObjectPtr<UInputAction> AimLock;

private:
	UInputAction* MakeAction(FName Name, bool bIs2D);
};
