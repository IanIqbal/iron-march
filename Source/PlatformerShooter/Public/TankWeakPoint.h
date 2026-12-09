// Iron March - a shootable weak point on the tank boss (the treads, then the hatch).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TankWeakPoint.generated.h"

class UBoxComponent;
class UStaticMeshComponent;
class UHealthComponent;

/**
 * The tank's hull is solid level geometry: bullets just stop on it. Only these weak points take damage.
 * Each is a small actor with its own health, attached to the tank. While "armoured" it has no collision,
 * so bullets and explosions ignore it.
 */
UCLASS()
class PLATFORMERSHOOTER_API ATankWeakPoint : public AActor
{
	GENERATED_BODY()

public:
	ATankWeakPoint();

	virtual void Tick(float DeltaSeconds) override;

	/** Size (half extents, cm), health and look. Called by the tank right after spawning. */
	void Setup(const FVector& HalfSize, float MaxHealth, const FLinearColor& Color);

	/** Exposed = can be shot. Armoured = invisible to bullets. */
	void SetExposed(bool bExposed);
	bool IsExposed() const { return bIsExposed; }

	UHealthComponent* GetHealth() const { return Health; }

private:
	UFUNCTION()
	void HandleHealthChanged(float CurrentHealth, float MaxHealth);

	UPROPERTY(VisibleAnywhere, Category = "Weak Point")
	TObjectPtr<UBoxComponent> Box;

	UPROPERTY(VisibleAnywhere, Category = "Weak Point")
	TObjectPtr<UStaticMeshComponent> Visual;

	UPROPERTY(VisibleAnywhere, Category = "Weak Point")
	TObjectPtr<UHealthComponent> Health;

	FLinearColor BaseColor = FLinearColor::Yellow;
	bool bIsExposed = false;
	float FlashTime = 0.f; // white flash when hit, so the player sees the damage land
	float PulseTime = 0.f;
};
