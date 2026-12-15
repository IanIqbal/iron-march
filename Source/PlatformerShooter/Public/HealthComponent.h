// Iron March - health for anything that can be hurt (Kade, enemies, barrels).

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "IronMarchTypes.h"
#include "HealthComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FIronHealthChanged, float, CurrentHealth, float, MaxHealth);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FIronDeath, AController*, Killer);

/**
 * Listens to the owner's "took damage" event, subtracts health and announces death.
 * Also stores which team the owner is on, so bullets and explosions can skip friends.
 */
UCLASS(ClassGroup = (IronMarch), meta = (BlueprintSpawnableComponent))
class PLATFORMERSHOOTER_API UHealthComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHealthComponent();

	UPROPERTY(EditAnywhere, Category = "Health", meta = (ClampMin = "1"))
	float MaxHealth = 100.f;

	UPROPERTY(EditAnywhere, Category = "Health")
	EIronTeam Team = EIronTeam::Neutral;

	/** Only damage from the player (Kade, or explosions he set off) counts. Enemy bullets and grenades are ignored. */
	UPROPERTY(EditAnywhere, Category = "Health")
	bool bOnlyPlayerCanDamage = false;

	/** Explosion blood on soldiers, as a multiple of a bullet hit's splatter (more splats, a bit bigger). */
	UPROPERTY(EditAnywhere, Category = "Health", meta = (ClampMin = "0"))
	float ExplosionBloodAmount = 1.6f;

	/** Fired whenever health goes up or down. */
	UPROPERTY(BlueprintAssignable, Category = "Health")
	FIronHealthChanged OnHealthChanged;

	/** Fired once, when health reaches zero. */
	UPROPERTY(BlueprintAssignable, Category = "Health")
	FIronDeath OnDeath;

	float GetHealth() const { return CurrentHealth; }
	float GetHealthPercent() const { return CurrentHealth / MaxHealth; }
	bool IsDead() const { return bIsDead; }
	bool IsFull() const { return CurrentHealth >= MaxHealth; }

	/** Adds health. Returns false (and does nothing) if already full or dead. */
	bool Heal(float Amount);

	/** Direction the latest hit travelled (for a death that falls the right way). Zero if unknown. */
	FVector GetLastHitDirection() const { return LastHitDirection; }

	/** True if the latest hit was an explosion (grenade, rocket, barrel). */
	bool WasLastHitExplosive() const { return bLastHitExplosive; }

	/** Team of an actor, read from its HealthComponent. Actors without one are Neutral. */
	static EIronTeam GetTeamOf(const AActor* Actor);

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleAnyDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType,
		AController* InstigatedBy, AActor* DamageCauser);

	float CurrentHealth = 0.f;
	bool bIsDead = false;

	FVector LastHitDirection = FVector::ZeroVector;
	bool bLastHitExplosive = false;
};
