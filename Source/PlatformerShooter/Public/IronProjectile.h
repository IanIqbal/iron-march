// Iron March - a bullet. Used by Kade and by enemies.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "IronMarchTypes.h"
#include "IronProjectile.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UProjectileMovementComponent;
class AIronExplosion;

/**
 * A fast, visible bullet (not an instant hitscan), so players can see and dodge enemy fire.
 * - Stops on level geometry (WorldStatic).
 * - Passes through anything without health and anyone on its own team.
 * - Damages and disappears on the first enemy, barrel, etc. it touches.
 */
UCLASS()
class PLATFORMERSHOOTER_API AIronProjectile : public AActor
{
	GENERATED_BODY()

public:
	AIronProjectile();

	/** Spawns and launches a bullet. Shooter is the pawn who fired (used for damage credit and team).
	 *  BulletClass lets a Blueprint child (e.g. BP_IronProjectile) be spawned; null = this C++ class. */
	static AIronProjectile* Fire(APawn* Shooter, const FVector& Location, const FVector& Direction,
		float Damage, float Speed, float Size, const FLinearColor& Color,
		TSubclassOf<AIronProjectile> BulletClass = nullptr);

	/** Turns this bullet into a rocket: it explodes wherever it hits (used by the launcher). */
	void MakeExplosive(float InExplosionDamage, float InExplosionRadius, TSubclassOf<AIronExplosion> InExplosionClass);

	/** The small flash spawned where the bullet hits something. */
	UPROPERTY(EditDefaultsOnly, Category = "Projectile")
	TSubclassOf<AIronExplosion> ImpactEffectClass;

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void HandleStop(const FHitResult& ImpactResult);

	UPROPERTY(VisibleAnywhere, Category = "Projectile")
	TObjectPtr<USphereComponent> Collision;

	/** What the bullet looks like. Each weapon's projectile Blueprint (BP_Projectile_*) picks the mesh, material
	 *  and scale here; the gun's BulletSize multiplies that scale and its TracerColor tints it. */
	UPROPERTY(VisibleAnywhere, Category = "Projectile")
	TObjectPtr<UStaticMeshComponent> Visual;

	UPROPERTY(VisibleAnywhere, Category = "Projectile")
	TObjectPtr<UProjectileMovementComponent> Movement;

	/** Explodes if this is a rocket, then removes the bullet. */
	void Impact(const FVector& Location, float FlashSize, const FLinearColor& FlashColor);

	EIronTeam Team = EIronTeam::Neutral;
	float Damage = 10.f;
	float ExplosionDamage = 0.f;
	float ExplosionRadius = 0.f; // 0 = an ordinary bullet
	TSubclassOf<AIronExplosion> ExplosionClass;
	FLinearColor Color = FLinearColor::Yellow;
};
