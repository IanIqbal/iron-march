// Iron March - Sniper: a red laser warns you, then one big shot.

#pragma once

#include "CoreMinimal.h"
#include "ConscriptCharacter.h"
#include "SniperCharacter.generated.h"

/**
 * Holds position (rooftops, towers) and aims freely instead of in 8 directions.
 * During the warning a laser follows Kade; for the last AimLockTime seconds it stops and blinks,
 * then the shot follows the laser exactly.
 * Counter (GDD): break line of sight, crouch, or kill him while the laser is still aiming.
 */
UCLASS()
class PLATFORMERSHOOTER_API ASniperCharacter : public AConscriptCharacter
{
	GENERATED_BODY()

public:
	ASniperCharacter();

	virtual void Tick(float DeltaSeconds) override;
	virtual void SetTelegraph(bool bOn) override;

	/** Longest the laser can be, in cm. */
	UPROPERTY(EditDefaultsOnly, Category = "Sniper")
	float LaserLength = 3000.f;

protected:
	virtual void HandleDeath(AController* Killer) override;

private:
	/** A very thin red cube from the muzzle to the first wall it touches. */
	UPROPERTY(VisibleAnywhere, Category = "Visual")
	TObjectPtr<UStaticMeshComponent> Laser;
};
