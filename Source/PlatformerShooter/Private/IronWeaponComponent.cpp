// Iron March - Kade's weapons.

#include "IronWeaponComponent.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "IronExplosion.h"
#include "IronMarchTypes.h"
#include "IronProjectile.h"
#include "TimerManager.h"

UIronWeaponComponent::UIronWeaponComponent()
{
	PrimaryComponentTick.bCanEverTick = false; // the owner calls UpdateFiring from its own Tick
}

void UIronWeaponComponent::SetVisuals(UStaticMeshComponent* InGun, UStaticMeshComponent* InBarrelPart, UStaticMeshComponent* InMagazinePart)
{
	GunMesh = InGun;
	GreyboxGunShape = InGun ? InGun->GetStaticMesh() : nullptr;
	BarrelPartMesh = InBarrelPart;
	MagazinePartMesh = InMagazinePart;
}

// =============================================================================
// Primary and mods
// =============================================================================

void UIronWeaponComponent::EquipPrimary(UIronWeaponData* Weapon)
{
	if (!Weapon || Weapon->bIsHeavy)
	{
		return;
	}
	Primary = Weapon;
	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(ReloadTimer);
	}
	bReloading = false;
	AmmoInMagazine = GetActiveStats().MagazineSize;
	RefreshVisuals();
}

void UIronWeaponComponent::FitMod(EIronModSlot Slot, UIronWeaponMod* Mod)
{
	if (!Primary)
	{
		return;
	}
	FIronFittedMods& Mods = FittedMods.FindOrAdd(Primary);
	(Slot == EIronModSlot::Barrel ? Mods.Barrel : Mods.Magazine) = Mod;

	// A new magazine mod changes capacity, so start with a full one.
	if (Slot == EIronModSlot::Magazine && !Heavy)
	{
		bReloading = false;
		AmmoInMagazine = GetActiveStats().MagazineSize;
	}
	RefreshVisuals();
}

UIronWeaponMod* UIronWeaponComponent::GetFittedMod(EIronModSlot Slot) const
{
	const FIronFittedMods* Mods = Primary ? FittedMods.Find(Primary) : nullptr;
	if (!Mods)
	{
		return nullptr;
	}
	return Slot == EIronModSlot::Barrel ? Mods->Barrel.Get() : Mods->Magazine.Get();
}

void UIronWeaponComponent::SetAllFittedMods(const TMap<TObjectPtr<UIronWeaponData>, FIronFittedMods>& Mods)
{
	FittedMods = Mods;
	AmmoInMagazine = GetActiveStats().MagazineSize;
	RefreshVisuals();
}

// =============================================================================
// Heavy pickups
// =============================================================================

void UIronWeaponComponent::GiveHeavy(UIronWeaponData* Weapon)
{
	if (!Weapon)
	{
		return;
	}
	Heavy = Weapon;
	HeavyAmmo = Weapon->HeavyAmmo;
	bReloading = false;
	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(ReloadTimer);
	}
	RefreshVisuals();
}

// =============================================================================
// Firing
// =============================================================================

UIronWeaponComponent::FStats UIronWeaponComponent::GetActiveStats() const
{
	FStats Stats;
	const UIronWeaponData* Weapon = GetActiveWeapon();
	if (!Weapon)
	{
		return Stats;
	}

	Stats.FireInterval = Weapon->FireInterval;
	Stats.Damage = Weapon->Damage;
	Stats.Spread = Weapon->SpreadDegrees;
	Stats.MagazineSize = Weapon->MagazineSize;
	Stats.ReloadTime = Weapon->ReloadTime;

	// Mods only ever apply to the primary (GDD: heavy pickups are never modded).
	if (!Heavy)
	{
		for (const UIronWeaponMod* Mod : { GetFittedMod(EIronModSlot::Barrel), GetFittedMod(EIronModSlot::Magazine) })
		{
			if (Mod)
			{
				Stats.FireInterval *= Mod->FireIntervalMultiplier;
				Stats.Damage *= Mod->DamageMultiplier;
				Stats.Spread *= Mod->SpreadMultiplier;
				Stats.MagazineSize = FMath::Max(1, FMath::RoundToInt(Stats.MagazineSize * Mod->MagazineMultiplier));
				Stats.ReloadTime *= Mod->ReloadTimeMultiplier;
			}
		}
	}
	return Stats;
}

int32 UIronWeaponComponent::GetMagazineSize() const
{
	return Heavy ? Heavy->HeavyAmmo : GetActiveStats().MagazineSize;
}

float UIronWeaponComponent::GetMuzzleLength() const
{
	const UIronWeaponData* Weapon = GetActiveWeapon();
	return Weapon ? Weapon->GetMuzzleLength() : 75.f;
}

void UIronWeaponComponent::UpdateFiring(float DeltaSeconds, bool bTriggerHeld, const FVector& MuzzleLocation, const FVector& AimDirection)
{
	FireCooldown = FMath::Max(FireCooldown - DeltaSeconds, 0.f);
	if (!GetActiveWeapon() || !bTriggerHeld || bReloading || FireCooldown > 0.f)
	{
		return;
	}
	if (!Heavy && AmmoInMagazine <= 0)
	{
		StartReload();
		return;
	}

	FireOneShot(MuzzleLocation, AimDirection);
	FireCooldown = GetActiveStats().FireInterval;
}

void UIronWeaponComponent::FireOneShot(const FVector& MuzzleLocation, const FVector& AimDirection)
{
	APawn* Shooter = Cast<APawn>(GetOwner());
	const UIronWeaponData* Weapon = GetActiveWeapon();
	const FStats Stats = GetActiveStats();

	for (int32 Pellet = 0; Pellet < Weapon->PelletCount; ++Pellet)
	{
		// One bullet: random spread. Several pellets: an even fan across the spread, plus a little jitter.
		float Angle = FMath::FRandRange(-Stats.Spread, Stats.Spread);
		if (Weapon->PelletCount > 1)
		{
			const float T = static_cast<float>(Pellet) / (Weapon->PelletCount - 1); // 0..1
			Angle = FMath::Lerp(-Stats.Spread, Stats.Spread, T) + FMath::FRandRange(-1.5f, 1.5f);
		}
		const FVector Direction = IronMarch::RotateInPlane(AimDirection, Angle);

		AIronProjectile* Bullet = AIronProjectile::Fire(Shooter, MuzzleLocation, Direction, Stats.Damage,
			Weapon->BulletSpeed, Weapon->BulletSize, Weapon->TracerColor, Weapon->ProjectileClass);
		if (!Bullet)
		{
			continue;
		}
		if (Weapon->MaxRange > 0.f)
		{
			Bullet->SetLifeSpan(Weapon->MaxRange / Weapon->BulletSpeed); // shotgun pellets fade out at short range
		}
		if (Weapon->ExplosionRadius > 0.f)
		{
			Bullet->MakeExplosive(Weapon->ExplosionDamage, Weapon->ExplosionRadius, Weapon->ExplosionClass);
		}
	}

	// Muzzle flash: the gun's Niagara effect, or a greybox flash ball if it has none.
	if (!IronMarch::SpawnMuzzleFlash(this, Weapon->MuzzleFlash, MuzzleLocation, AimDirection, Weapon->MuzzleFlashScale))
	{
		AIronExplosion::SpawnEffect(GetWorld(), MuzzleLocation, 18.f * Weapon->BulletSize, Weapon->TracerColor, 0.05f);
	}

	if (Heavy)
	{
		if (--HeavyAmmo <= 0)
		{
			// Out of heavy ammo: drop it and go back to the primary.
			Heavy = nullptr;
			RefreshVisuals();
		}
	}
	else if (--AmmoInMagazine <= 0)
	{
		StartReload(); // auto-reload when empty
	}
}

void UIronWeaponComponent::StartReload()
{
	if (Heavy || bReloading || !Primary || AmmoInMagazine >= GetActiveStats().MagazineSize)
	{
		return; // heavy weapons never reload
	}
	bReloading = true;
	GetWorld()->GetTimerManager().SetTimer(ReloadTimer, this, &UIronWeaponComponent::FinishReload, GetActiveStats().ReloadTime, false);
}

void UIronWeaponComponent::FinishReload()
{
	bReloading = false;
	AmmoInMagazine = GetActiveStats().MagazineSize; // infinite reserve: the magazine just refills
}

void UIronWeaponComponent::StopEverything()
{
	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(ReloadTimer);
	}
	bReloading = false;
}

// =============================================================================
// Visuals: the gun's shape and colour come from the data asset, mods add visible parts
// =============================================================================

void UIronWeaponComponent::RefreshVisuals()
{
	const UIronWeaponData* Weapon = GetActiveWeapon();
	if (!GunMesh || !Weapon)
	{
		return;
	}

	float GunLength = 0.f;
	if (Weapon->GunModel)
	{
		// Real mesh: use its own materials and the placement from the data asset.
		GunMesh->SetStaticMesh(Weapon->GunModel);
		GunMesh->EmptyOverrideMaterials();
		GunMesh->SetRelativeTransform(Weapon->GunModelTransform);
		GunLength = Weapon->GunModelLength;
	}
	else
	{
		// Greybox: the gun cube grows forward from the grip (the aim pivot), so its centre is half its length out.
		GunMesh->SetStaticMesh(GreyboxGunShape);
		GunMesh->SetRelativeRotation(FRotator::ZeroRotator);
		GunMesh->SetRelativeScale3D(Weapon->GunScale);
		GunMesh->SetRelativeLocation(FVector(Weapon->GunScale.X * 50.f, 0.f, 0.f));
		IronMarch::Paint(GunMesh, Weapon->GunColor);
		GunLength = Weapon->GunScale.X * 100.f;
	}

	const float MuzzleX = GunLength;
	const float MiddleX = GunLength * 0.5f;

	auto ShowPart = [](UStaticMeshComponent* Part, const UIronWeaponMod* Mod, float AnchorX)
	{
		if (!Part)
		{
			return;
		}
		Part->SetVisibility(Mod != nullptr);
		if (Mod)
		{
			Part->SetRelativeLocation(FVector(AnchorX, 0.f, 0.f) + Mod->PartOffset);
			Part->SetRelativeScale3D(Mod->PartScale);
			IronMarch::Paint(Part, Mod->PartColor);
		}
	};

	// While holding a heavy weapon the primary's mods aren't on screen.
	ShowPart(BarrelPartMesh, Heavy ? nullptr : GetFittedMod(EIronModSlot::Barrel), MuzzleX);
	ShowPart(MagazinePartMesh, Heavy ? nullptr : GetFittedMod(EIronModSlot::Magazine), MiddleX);
}
