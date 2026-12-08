// Iron March - the Conscript's brain: a small state machine.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "ConscriptAIController.generated.h"

class AConscriptCharacter;

/**
 * Conscripts are about readable patterns, not tactics:
 *
 *   Advance  -> walk toward Kade until within PreferredRange
 *   Warn     -> gun glows red, aim is locked (this is the player's cue to dodge or crouch)
 *   Burst    -> fire a few bullets along the locked aim
 *   Cooldown -> short pause, may keep walking, then back to Advance
 */
UCLASS()
class PLATFORMERSHOOTER_API AConscriptAIController : public AAIController
{
	GENERATED_BODY()

public:
	AConscriptAIController();

	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditDefaultsOnly, Category = "Conscript AI")
	float FireRange = 1300.f; // roughly the half-width of the screen, so they never shoot from off-screen

	UPROPERTY(EditDefaultsOnly, Category = "Conscript AI")
	float WarnTime = 0.5f;

	UPROPERTY(EditDefaultsOnly, Category = "Conscript AI")
	int32 BurstCount = 3;

	UPROPERTY(EditDefaultsOnly, Category = "Conscript AI")
	float ShotInterval = 0.15f;

	UPROPERTY(EditDefaultsOnly, Category = "Conscript AI")
	float CooldownMin = 1.3f;

	UPROPERTY(EditDefaultsOnly, Category = "Conscript AI")
	float CooldownMax = 2.4f;

	/** If cover blocks the view of Kade, keep walking toward him (instead of standing behind a wall forever). */
	UPROPERTY(EditDefaultsOnly, Category = "Conscript AI")
	bool bAdvanceUntilVisible = true;

	/** If walking but not moving for this long (blocked by a step, wall or barrel), jump. */
	UPROPERTY(EditDefaultsOnly, Category = "Conscript AI")
	float StuckJumpDelay = 0.25f;

protected:
	virtual void OnPossess(APawn* InPawn) override;

private:
	enum class EState : uint8 { Advance, Warn, Burst, Cooldown };

	void EnterState(EState NewState);

	EState State = EState::Advance;
	float StateTimer = 0.f;
	float StuckTime = 0.f;
	int32 ShotsLeft = 0;

	/** Each Conscript stops at a slightly different distance, so a group spreads out instead of stacking. */
	float PreferredRange = 800.f;
};
