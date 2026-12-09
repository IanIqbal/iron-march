// Iron March - a thrown grenade.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "IronMarchTypes.h"
#include "IronGrenade.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UProjectileMovementComponent;
class AIronExplosion;

/**
 * Flies in an arc, bounces off the level, and explodes after a short fuse
 * or straight away when it touches an enemy.
 */
UCLASS()
class PLATFORMERSHOOTER_API AIronGrenade : public AActor
{
	GENERATED_BODY()

public:
	AIronGrenade();

	/** Grenades fall faster than real life so arcs are short and readable. Enemy throws use this to aim. */
	static constexpr float GravityScale = 1.6f;

	/** Spawns a grenade moving with Velocity (world space, cm/s).
	 *  GrenadeClass lets a Blueprint child (e.g. BP_IronGrenade) be spawned; null = this C++ class. */
	static AIronGrenade* Throw(APawn* Thrower, const FVector& Location, const FVector& Velocity,
		TSubclassOf<AIronGrenade> GrenadeClass = nullptr);

	/** Changes an already-thrown grenade (enemy grenades are weaker, slower to go off, and red). Restarts the fuse. */
	void Configure(float InDamage, float InRadius, float InFuseTime, const FLinearColor& Color);

	/** The fireball shown when the grenade goes off. */
	UPROPERTY(EditDefaultsOnly, Category = "Grenade")
	TSubclassOf<AIronExplosion> ExplosionClass;

	UPROPERTY(EditDefaultsOnly, Category = "Grenade")
	float FuseTime = 1.4f;

	UPROPERTY(EditDefaultsOnly, Category = "Grenade")
	float Damage = 120.f;

	UPROPERTY(EditDefaultsOnly, Category = "Grenade")
	float Radius = 350.f;

protected:
	virtual void BeginPlay() override;

private:
	void Explode();

	UFUNCTION()
	void HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UPROPERTY(VisibleAnywhere, Category = "Grenade")
	TObjectPtr<USphereComponent> Collision;

	UPROPERTY(VisibleAnywhere, Category = "Grenade")
	TObjectPtr<UStaticMeshComponent> Visual;

	UPROPERTY(VisibleAnywhere, Category = "Grenade")
	TObjectPtr<UProjectileMovementComponent> Movement;

	EIronTeam Team = EIronTeam::Neutral;
	bool bExploded = false;
	FTimerHandle FuseTimer;
};
