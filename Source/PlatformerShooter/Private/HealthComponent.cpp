// Iron March - health component.

#include "HealthComponent.h"

#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "IronExplosion.h"
#include "IronProjectile.h"

UHealthComponent::UHealthComponent()
{
	PrimaryComponentTick.bCanEverTick = false; // health only changes on events, no need to tick
}

void UHealthComponent::BeginPlay()
{
	Super::BeginPlay();

	CurrentHealth = MaxHealth;

	// Every actor has OnTakeAnyDamage. UGameplayStatics::ApplyDamage / ApplyRadialDamage end up here.
	GetOwner()->OnTakeAnyDamage.AddDynamic(this, &UHealthComponent::HandleAnyDamage);
}

void UHealthComponent::HandleAnyDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType,
	AController* InstigatedBy, AActor* DamageCauser)
{
	if (bIsDead || Damage <= 0.f)
	{
		return;
	}

	// No friendly fire: if whoever caused this is on my team, ignore it.
	// (Neutral things like barrels can always be hurt.)
	const APawn* Attacker = InstigatedBy ? InstigatedBy->GetPawn() : nullptr;
	if (Team != EIronTeam::Neutral && Attacker && GetTeamOf(Attacker) == Team)
	{
		return;
	}

	// Some things (explosive barrels) only react to the player.
	if (bOnlyPlayerCanDamage && GetTeamOf(Attacker) != EIronTeam::Player)
	{
		return;
	}

	// Remember how this hit arrived: a bullet travels along its velocity, a blast pushes away from its centre.
	bLastHitExplosive = DamageType && DamageType->IsA<UIronExplosionDamage>();
	LastHitDirection = FVector::ZeroVector;
	if (DamageCauser)
	{
		const FVector CauserVelocity = DamageCauser->GetVelocity();
		LastHitDirection = (!bLastHitExplosive && !CauserVelocity.IsNearlyZero())
			? CauserVelocity.GetSafeNormal()
			: (GetOwner()->GetActorLocation() - DamageCauser->GetActorLocation()).GetSafeNormal();
	}

	// Explosions (grenades, rockets, tank shells, barrels) bleed soldiers too. Bullets do their own blood,
	// at the exact spot they hit. Heavier than a bullet, and thrown away from the blast.
	ACharacter* Soldier = Cast<ACharacter>(GetOwner());
	if (bLastHitExplosive && Soldier)
	{
		const FVector Chest = Soldier->GetActorLocation() + FVector(0.f, 0.f, 30.f);
		AIronProjectile::SplatterBloodAt(GetDefault<AIronProjectile>(), GetWorld(), Chest, Soldier, LastHitDirection,
			ExplosionBloodAmount, DamageCauser);
	}

	CurrentHealth = FMath::Max(CurrentHealth - Damage, 0.f);
	OnHealthChanged.Broadcast(CurrentHealth, MaxHealth);

	if (CurrentHealth <= 0.f)
	{
		bIsDead = true;
		OnDeath.Broadcast(InstigatedBy);
	}
}

bool UHealthComponent::Heal(float Amount)
{
	if (bIsDead || IsFull() || Amount <= 0.f)
	{
		return false;
	}
	CurrentHealth = FMath::Min(CurrentHealth + Amount, MaxHealth);
	OnHealthChanged.Broadcast(CurrentHealth, MaxHealth);
	return true;
}

EIronTeam UHealthComponent::GetTeamOf(const AActor* Actor)
{
	const UHealthComponent* Health = Actor ? Actor->FindComponentByClass<UHealthComponent>() : nullptr;
	return Health ? Health->Team : EIronTeam::Neutral;
}
