// Iron March - explosions: radial damage plus a simple greybox "fireball".

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/DamageType.h"
#include "IronExplosion.generated.h"

/** Damage type of every explosion (grenades, rockets, barrels), so victims can tell a blast from a bullet. */
UCLASS()
class PLATFORMERSHOOTER_API UIronExplosionDamage : public UDamageType
{
	GENERATED_BODY()
};

class UStaticMeshComponent;
class UNiagaraSystem;

/**
 * A sphere that grows quickly and disappears. Used, very small, as a bullet impact flash, and for explosions
 * until the explosion class (BP_IronExplosion) has a Niagara ExplosionEffect.
 */
UCLASS()
class PLATFORMERSHOOTER_API AIronExplosion : public AActor
{
	GENERATED_BODY()

public:
	AIronExplosion();

	virtual void Tick(float DeltaSeconds) override;

	/** Damages everything within Radius (less at the edge) and shows a fireball.
	 *  EffectClass picks which explosion class (e.g. BP_IronExplosion) to show; null = this C++ class. */
	static void Explode(UWorld* World, const FVector& Location, float Damage, float Radius,
		AActor* DamageCauser, AController* InstigatedBy, TSubclassOf<AIronExplosion> EffectClass = nullptr);

	/** The look of an explosion with no damage: EffectClass's Niagara ExplosionEffect if it has one, otherwise the ball. */
	static void SpawnFireball(UWorld* World, const FVector& Location, float Radius, TSubclassOf<AIronExplosion> EffectClass = nullptr);

	/** Niagara fireball for explosions (grenades, rockets, barrels, the tank). Null = the greybox ball. */
	UPROPERTY(EditDefaultsOnly, Category = "Explosion")
	TObjectPtr<UNiagaraSystem> ExplosionEffect;

	/** Blast radius (cm) at which ExplosionEffect plays at its authored size; bigger blasts scale it up. */
	UPROPERTY(EditDefaultsOnly, Category = "Explosion", meta = (ClampMin = "1"))
	float EffectReferenceRadius = 300.f;

	/** Only the greybox ball, no damage (also the small bullet impact flash). */
	static void SpawnEffect(UWorld* World, const FVector& Location, float Radius, const FLinearColor& Color, float Duration,
		TSubclassOf<AIronExplosion> EffectClass = nullptr);

private:
	UPROPERTY(VisibleAnywhere, Category = "Explosion")
	TObjectPtr<UStaticMeshComponent> Ball;

	float MaxRadius = 100.f;
	float Duration = 0.3f;
	float Elapsed = 0.f;
	FLinearColor Color = FLinearColor(1.f, 0.45f, 0.05f);
};
