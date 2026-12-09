// Iron March - Grenadier.

#include "GrenadierCharacter.h"

#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "HealthComponent.h"
#include "IronGrenade.h"
#include "IronMarchTypes.h"
#include "Kismet/GameplayStatics.h"

AGrenadierCharacter::AGrenadierCharacter()
{
	// Looks: same soldier, darker uniform and an orange beret, short stubby weapon.
	UniformColor = FLinearColor(0.18f, 0.2f, 0.08f);
	BeretColor = FLinearColor(0.8f, 0.35f, 0.02f);
	GunScale = FVector(0.45f, 0.12f, 0.14f);

	// Fights from further back with one slow, readable throw.
	PreferredRangeMin = 700.f;
	PreferredRangeMax = 1050.f;
	FireRange = 1200.f;
	WarnTime = 0.75f;
	BurstCount = 1;
	CooldownMin = 2.2f;
	CooldownMax = 3.2f;
	bCanFireLow = false;
	ScrapValue = 15;

	Health->MaxHealth = 80.f; // one more rifle hit than a Conscript

	// Held over his shoulder while winding up; hidden until the warning starts.
	HeldGrenade = IronMarch::CreateShape(this, TEXT("HeldGrenade"), EIronShape::Sphere, GetCapsuleComponent(), FVector(-15.f, 0.f, 110.f), FVector(0.3f));
	HeldGrenade->SetVisibility(false);

	GrenadeClass = AIronGrenade::StaticClass();
}

void AGrenadierCharacter::SetTelegraph(bool bOn)
{
	Super::SetTelegraph(bOn);
	HeldGrenade->SetVisibility(bOn);
	IronMarch::Paint(HeldGrenade, FLinearColor(1.f, 0.1f, 0.f));
}

void AGrenadierCharacter::FireShot()
{
	const APawn* Target = UGameplayStatics::GetPlayerPawn(this, 0);
	if (IsDead() || !Target)
	{
		return;
	}

	// Throw from over his shoulder to Kade's feet. The engine works out the launch velocity for that arc.
	const FVector Start = HeldGrenade->GetComponentLocation();
	const FVector End = Target->GetActorLocation() - FVector(0.f, 0.f, 80.f);
	const float Gravity = GetWorld()->GetGravityZ() * AIronGrenade::GravityScale;

	FVector Velocity;
	if (!UGameplayStatics::SuggestProjectileVelocity_CustomArc(this, Velocity, Start, End, Gravity, ThrowArc))
	{
		return;
	}

	if (AIronGrenade* Grenade = AIronGrenade::Throw(this, Start, Velocity, GrenadeClass))
	{
		Grenade->Configure(GrenadeDamage, GrenadeRadius, GrenadeFuse, FLinearColor(0.8f, 0.1f, 0.02f));
	}
}
