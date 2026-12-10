// Iron March - Sniper.

#include "SniperCharacter.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "IronMarchTypes.h"

ASniperCharacter::ASniperCharacter()
{
	// Looks: grey-green uniform, black beret, long thin rifle.
	UniformColor = FLinearColor(0.2f, 0.24f, 0.2f);
	BeretColor = FLinearColor(0.03f, 0.03f, 0.03f);
	GunScale = FVector(1.1f, 0.07f, 0.09f);
	GunModel = nullptr; // long greybox rifle by default; BP_Sniper sets the real sniper rifle mesh

	// One big, slow-to-arrive, clearly-announced shot.
	bHoldsPosition = true;
	bSnapAimToEightWay = false;
	bCanFireLow = false;
	FireRange = 1500.f;
	WarnTime = 1.3f;
	AimLockTime = 0.35f;
	BurstCount = 1;
	CooldownMin = 2.f;
	CooldownMax = 2.8f;
	BulletDamage = 35.f;
	BulletSpeed = 5500.f;
	BulletSize = 2.2f;
	ScrapValue = 20;

	// Attached to the aim pivot so it always points where the gun points.
	Laser = IronMarch::CreateShape(this, TEXT("Laser"), EIronShape::Cube, AimPivot, FVector::ZeroVector, FVector(1.f, 0.02f, 0.02f));
	Laser->SetCastShadow(false);
	Laser->SetVisibility(false);
}

void ASniperCharacter::SetTelegraph(bool bOn)
{
	Super::SetTelegraph(bOn);
	Laser->SetVisibility(bOn);
	IronMarch::Paint(Laser, FLinearColor(1.f, 0.f, 0.f));
}

void ASniperCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!bTelegraphOn || IsDead())
	{
		return;
	}

	// Stop the laser at the first wall or character, so it shows exactly what the shot will hit.
	const FVector Start = GetMuzzleLocation();
	const FVector End = Start + GetAimDirection() * LaserLength;
	FCollisionObjectQueryParams HitTypes(ECC_WorldStatic);
	HitTypes.AddObjectTypesToQuery(ECC_Pawn);
	FCollisionQueryParams Ignore(TEXT("SniperLaser"), false, this);
	FHitResult Hit;
	const bool bHit = GetWorld()->LineTraceSingleByObjectType(Hit, Start, End, HitTypes, Ignore);
	const float Length = bHit ? Hit.Distance : LaserLength;

	// The laser cube is centred on its position, so move it half its length forward from the muzzle.
	const float MuzzleX = MuzzleLength - 5.f; // the gun's tip, for the greybox gun or a real model
	Laser->SetRelativeLocation(FVector(MuzzleX + Length * 0.5f, 0.f, 0.f));
	Laser->SetRelativeScale3D(FVector(Length / 100.f, 0.02f, 0.02f));

	// Aim locked: blink fast. This is the "move now" cue.
	const bool bLocked = TelegraphTime > WarnTime - AimLockTime;
	Laser->SetVisibility(!bLocked || FMath::Fmod(TelegraphTime, 0.1f) < 0.06f);
}

void ASniperCharacter::HandleDeath(AController* Killer)
{
	Laser->SetVisibility(false);
	Super::HandleDeath(Killer);
}
