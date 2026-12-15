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
class UNiagaraSystem;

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

	/** Blood splat stuck onto nearby walls and floors when the bullet hits a soldier (Kade or an enemy).
	 *  Default: NS_IronBloodHit, a play-once copy of the Vefects floor splat. Null = no blood. */
	UPROPERTY(EditDefaultsOnly, Category = "Projectile|Blood")
	TObjectPtr<UNiagaraSystem> BloodSplatEffect;

	/** Size of each splat on walls (1 = as authored, roughly 70 cm across). */
	UPROPERTY(EditDefaultsOnly, Category = "Projectile|Blood")
	float BloodSplatScale = 0.8f;

	/** Splats per hit on a wall, picked at random between Min and Max. */
	UPROPERTY(EditDefaultsOnly, Category = "Projectile|Blood")
	FIntPoint BloodWallSplats = FIntPoint(3, 5);

	/** The floor is seen almost edge-on by the side camera, so it gets more and bigger splats to still read. */
	UPROPERTY(EditDefaultsOnly, Category = "Projectile|Blood")
	FIntPoint BloodFloorSplats = FIntPoint(7, 10);

	/** Floor splat size as a multiple of BloodSplatScale. */
	UPROPERTY(EditDefaultsOnly, Category = "Projectile|Blood")
	float BloodFloorScaleMultiplier = 1.5f;

	/** Seconds a splat stays on a surface before it fades away. */
	UPROPERTY(EditDefaultsOnly, Category = "Projectile|Blood")
	float BloodSplatLifetime = 30.f;

	/** How far (cm) from the wound we look for a surface to splatter. Further surfaces stay clean. */
	UPROPERTY(EditDefaultsOnly, Category = "Projectile|Blood")
	float BloodSplatReach = 400.f;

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

	/** Paints blood on the floor below, the wall behind and the wall ahead of a wounded soldier. */
	void SplatterBlood(const FVector& WoundLocation, AActor* Victim);

public:
	/**
	 * Blood onto the floor under the victim, the wall behind them, and whatever is along ShotDirection.
	 * Uses the blood settings of Settings (a projectile, or the projectile class defaults).
	 * Amount scales the splat count and size (explosions use more than bullets).
	 * Shared by bullets (on hit) and the HealthComponent (explosions: grenades, rockets, shells, barrels).
	 */
	static void SplatterBloodAt(const AIronProjectile* Settings, UWorld* World, const FVector& WoundLocation,
		AActor* Victim, const FVector& ShotDirection, float Amount = 1.f, const AActor* AlsoIgnore = nullptr);

	EIronTeam Team = EIronTeam::Neutral;
	float Damage = 10.f;
	float ExplosionDamage = 0.f;
	float ExplosionRadius = 0.f; // 0 = an ordinary bullet
	TSubclassOf<AIronExplosion> ExplosionClass;
	FLinearColor Color = FLinearColor::Yellow;
};
