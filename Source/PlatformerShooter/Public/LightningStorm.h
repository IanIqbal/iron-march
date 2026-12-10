// Iron March - lightning flashes for the Storm Coast.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LightningStorm.generated.h"

class ALight;
class USoundBase;

/**
 * Every few seconds, flashes a light in the level (normally the "moon" directional light) twice,
 * like lightning, then plays thunder a moment later. The light must be Movable to change at runtime.
 */
UCLASS()
class PLATFORMERSHOOTER_API ALightningStorm : public AActor
{
	GENERATED_BODY()

public:
	ALightningStorm();

	virtual void Tick(float DeltaSeconds) override;

	/** The light that flashes. */
	UPROPERTY(EditAnywhere, Category = "Storm")
	TObjectPtr<ALight> FlashLight;

	/** Light intensity at the peak of a flash (lux for a directional light). */
	UPROPERTY(EditAnywhere, Category = "Storm")
	float FlashIntensity = 12.f;

	/** Random wait between strikes, in seconds. */
	UPROPERTY(EditAnywhere, Category = "Storm")
	float MinInterval = 4.f;

	UPROPERTY(EditAnywhere, Category = "Storm")
	float MaxInterval = 10.f;

	/** Optional thunder, played shortly after each flash. */
	UPROPERTY(EditAnywhere, Category = "Storm")
	TObjectPtr<USoundBase> ThunderSound;

protected:
	virtual void BeginPlay() override;

private:
	float NormalIntensity = 0.f;
	float NextStrike = 0.f;  // countdown to the next strike
	float StrikeTime = -1.f; // time since the current strike began (-1 = none)
	bool bThunderPlayed = false;
};
