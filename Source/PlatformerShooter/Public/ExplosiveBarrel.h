// Iron March - red barrel that explodes when shot. The only destructible object in Week 1.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ExplosiveBarrel.generated.h"

class UStaticMeshComponent;
class UHealthComponent;
class AIronExplosion;

UCLASS()
class PLATFORMERSHOOTER_API AExplosiveBarrel : public AActor
{
	GENERATED_BODY()

public:
	AExplosiveBarrel();

	virtual void OnConstruction(const FTransform& Transform) override;

	UPROPERTY(EditAnywhere, Category = "Barrel")
	float ExplosionDamage = 150.f;

	UPROPERTY(EditAnywhere, Category = "Barrel")
	float ExplosionRadius = 400.f;

	/** Barrel height in cm. Taller than a real barrel so standing shots (about 131 cm up) can hit it.
	 *  The pivot is the centre: place barrels at half this height above the floor. */
	UPROPERTY(EditAnywhere, Category = "Barrel")
	float BarrelHeight = 140.f;

	/** Short delay before exploding, so nearby barrels go off one after another (a chain reaction you can see). */
	UPROPERTY(EditAnywhere, Category = "Barrel")
	float ChainDelay = 0.12f;

	/** The fireball shown when the barrel blows up. */
	UPROPERTY(EditDefaultsOnly, Category = "Barrel")
	TSubclassOf<AIronExplosion> ExplosionClass;

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleDeath(AController* Killer);

	void Explode();

	UPROPERTY(VisibleAnywhere, Category = "Barrel")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, Category = "Barrel")
	TObjectPtr<UHealthComponent> Health;

	/** Whoever shot the barrel gets credit for the explosion (so Kade's barrels don't hurt Kade). */
	TWeakObjectPtr<AController> KillerController;
	FTimerHandle ExplodeTimer;
};
