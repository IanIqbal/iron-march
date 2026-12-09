// Iron March - the Conscript's brain: a small state machine.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "ConscriptAIController.generated.h"

class AConscriptCharacter;

/**
 * Enemies are about readable patterns, not tactics:
 *
 *   Advance  -> walk toward Kade until within PreferredRange
 *   Warn     -> gun glows red (Sniper: laser), aim locks (this is the player's cue to dodge or crouch)
 *   Burst    -> fire a few shots along the locked aim (Grenadier: lob a grenade)
 *   Cooldown -> short pause, may keep walking, then back to Advance
 *
 * The timings and ranges live on the enemy character (Category "Conscript|AI"),
 * so every enemy type uses this same brain with different numbers.
 */
UCLASS()
class PLATFORMERSHOOTER_API AConscriptAIController : public AAIController
{
	GENERATED_BODY()

public:
	AConscriptAIController();

	virtual void Tick(float DeltaSeconds) override;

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

	/** Each enemy stops at a slightly different distance, so a group spreads out instead of stacking. */
	float PreferredRange = 800.f;
};
