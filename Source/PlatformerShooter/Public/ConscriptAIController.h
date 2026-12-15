// Iron March - the Conscript's brain: a small state machine.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "ConscriptAIController.generated.h"

class AConscriptCharacter;
class ACoverWall;

/**
 * Enemies are about readable patterns, not tactics:
 *
 *   Advance  -> hold position while Kade is visible and within FireRange (guarding);
 *               otherwise walk toward him until within PreferredRange
 *   Warn     -> gun glows red (Sniper: laser), aim locks (this is the player's cue to dodge or crouch)
 *   Burst    -> fire a few shots along the locked aim (Grenadier: lob a grenade)
 *   Cooldown -> short pause, may keep walking, then back to Advance
 *
 * Cover (any enemy that can walk): every so often he looks for a free CoverWall spot on the far side
 * from Kade. He runs there first (no shooting on the way), then crouches behind it and only stands
 * up for Warn and Burst. If Kade gets past the wall, he leaves it and looks again.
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

	/** Look for CoverWalls to hide behind. */
	UPROPERTY(EditDefaultsOnly, Category = "Conscript AI|Cover")
	bool bUsesCover = true;

	/** The furthest he will walk to reach cover. */
	UPROPERTY(EditDefaultsOnly, Category = "Conscript AI|Cover")
	float CoverSearchDistance = 1000.f;

	/** Cover closer than this to Kade is ignored (too close to be safe). */
	UPROPERTY(EditDefaultsOnly, Category = "Conscript AI|Cover")
	float CoverMinDistance = 300.f;

	/** Seconds between looks for cover (cheap, but no need to do it every frame). */
	UPROPERTY(EditDefaultsOnly, Category = "Conscript AI|Cover")
	float CoverSearchInterval = 0.75f;

	/** Give up on reaching a spot (cover or rally) after this long, and fight from where he is. */
	UPROPERTY(EditDefaultsOnly, Category = "Conscript AI|Cover")
	float MoveGoalTimeout = 5.f;

	/** Called by a barracks once this enemy has marched out onto the play plane:
	 *  take cover if any is free, otherwise fan out a few steps toward Kade so the doorway doesn't clog. */
	void OnLeftBarracks(float DoorX);

	/** Called by a barracks right after spawning: do nothing at all (no aiming, no shooting, no walking)
	 *  while the barracks walks him out of the door. OnLeftBarracks ends it. */
	void BeginMarchOut() { bMarchingOut = true; }

protected:
	virtual void OnPossess(APawn* InPawn) override;

private:
	enum class EState : uint8 { Advance, Warn, Burst, Cooldown };

	void EnterState(EState NewState);

	/** Walk one frame toward Direction (-1 / +1 on X), hopping over anything that blocks him. */
	void WalkToward(AConscriptCharacter* Me, float Direction, float DeltaSeconds);

	bool TryTakeCover(AConscriptCharacter* Me, float PlayerX);
	void LeaveCover();

	EState State = EState::Advance;
	float StateTimer = 0.f;
	float StuckTime = 0.f;
	int32 ShotsLeft = 0;

	/** Each enemy stops at a slightly different distance, so a group spreads out instead of stacking. */
	float PreferredRange = 800.f;

	bool bMarchingOut = false; // being walked out of a barracks: the barracks is in charge
	bool bAwake = true;        // false for placed guards until Kade comes near (WaitForPlayerDistance)

	// --- Cover and rally spots ---
	TWeakObjectPtr<ACoverWall> Cover; // the wall whose spot he has claimed (on his way there, or in it)
	int32 CoverSide = 0;              // which spot: +1 right of the wall, -1 left
	bool bInCover = false;            // arrived: crouching behind it
	float CoverSearchTimer = 0.f;

	bool bHasMoveGoal = false;        // a rally spot to reach before fighting (after leaving a barracks)
	float MoveGoalX = 0.f;
	float MoveGoalTime = 0.f;         // how long he has been heading for the current spot
};
