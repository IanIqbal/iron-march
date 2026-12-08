// Iron March - explosions: radial damage plus a simple greybox "fireball".

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "IronExplosion.generated.h"

class UStaticMeshComponent;

/**
 * A sphere that grows quickly and disappears. Placeholder until we have Niagara effects.
 * Also used, very small, as a bullet impact flash.
 */
UCLASS()
class PLATFORMERSHOOTER_API AIronExplosion : public AActor
{
	GENERATED_BODY()

public:
	AIronExplosion();

	virtual void Tick(float DeltaSeconds) override;

	/** Damages everything within Radius (less at the edge) and shows a fireball. */
	static void Explode(UWorld* World, const FVector& Location, float Damage, float Radius,
		AActor* DamageCauser, AController* InstigatedBy);

	/** Only the visual effect, no damage. */
	static void SpawnEffect(UWorld* World, const FVector& Location, float Radius, const FLinearColor& Color, float Duration);

private:
	UPROPERTY(VisibleAnywhere, Category = "Explosion")
	TObjectPtr<UStaticMeshComponent> Ball;

	float MaxRadius = 100.f;
	float Duration = 0.3f;
	float Elapsed = 0.f;
	FLinearColor Color = FLinearColor(1.f, 0.45f, 0.05f);
};
