// Iron March - weapons and mods as Data Assets, so tuning never needs a code change.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "IronWeaponData.generated.h"

class AIronProjectile;
class AIronExplosion;
class UStaticMesh;
class UNiagaraSystem;

/** The two mod slots every primary has (GDD: "Barrel (damage and spread) and Magazine (capacity and reload)"). */
UENUM(BlueprintType)
enum class EIronModSlot : uint8
{
	Barrel,
	Magazine
};

/**
 * One bolt-on part for a primary weapon, bought with scrap at the workbench.
 * Stats are multipliers (1 = no change), and every mod has a visible greybox part on the gun.
 */
UCLASS(BlueprintType)
class PLATFORMERSHOOTER_API UIronWeaponMod : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Mod")
	FText DisplayName;

	/** One short line shown in the workbench menu, e.g. "+30% damage, tighter spread". */
	UPROPERTY(EditAnywhere, Category = "Mod")
	FText Description;

	UPROPERTY(EditAnywhere, Category = "Mod")
	EIronModSlot Slot = EIronModSlot::Barrel;

	/** Scrap cost. Paid once; afterwards the mod can be swapped on and off for free. */
	UPROPERTY(EditAnywhere, Category = "Mod", meta = (ClampMin = "0"))
	int32 Cost = 40;

	// --- Stat multipliers ---------------------------------------------------
	UPROPERTY(EditAnywhere, Category = "Mod|Stats")
	float DamageMultiplier = 1.f;

	UPROPERTY(EditAnywhere, Category = "Mod|Stats")
	float SpreadMultiplier = 1.f;

	/** Below 1 = fires faster. */
	UPROPERTY(EditAnywhere, Category = "Mod|Stats")
	float FireIntervalMultiplier = 1.f;

	UPROPERTY(EditAnywhere, Category = "Mod|Stats")
	float MagazineMultiplier = 1.f;

	/** Below 1 = reloads faster. */
	UPROPERTY(EditAnywhere, Category = "Mod|Stats")
	float ReloadTimeMultiplier = 1.f;

	// --- Visible part (a greybox cube attached to the gun) ------------------
	/** Where the part sits, in cm. Barrel parts: measured from the muzzle (+X sticks out further).
	 *  Magazine parts: measured from the middle of the gun (-Z hangs underneath). */
	UPROPERTY(EditAnywhere, Category = "Mod|Visual")
	FVector PartOffset = FVector(12.f, 0.f, 0.f);

	/** Size of the part, as a scale of a 100 cm cube. */
	UPROPERTY(EditAnywhere, Category = "Mod|Visual")
	FVector PartScale = FVector(0.3f, 0.08f, 0.08f);

	UPROPERTY(EditAnywhere, Category = "Mod|Visual")
	FLinearColor PartColor = FLinearColor(0.3f, 0.3f, 0.32f);
};

/**
 * A gun: a primary (Rifle, SMG, Shotgun) or a heavy pickup (Launcher, Minigun).
 * Kade's weapon component reads these numbers; nothing about a gun is hard-coded.
 */
UCLASS(BlueprintType)
class PLATFORMERSHOOTER_API UIronWeaponData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Weapon")
	FText DisplayName;

	// --- Firing -------------------------------------------------------------
	/** Seconds between shots while fire is held. */
	UPROPERTY(EditAnywhere, Category = "Weapon|Firing")
	float FireInterval = 0.11f;

	/** Damage of each bullet (each pellet, for shotguns). */
	UPROPERTY(EditAnywhere, Category = "Weapon|Firing")
	float Damage = 20.f;

	UPROPERTY(EditAnywhere, Category = "Weapon|Firing")
	float BulletSpeed = 5000.f;

	/** Random spread either side of the aim, in degrees. */
	UPROPERTY(EditAnywhere, Category = "Weapon|Firing")
	float SpreadDegrees = 2.f;

	/** Bullets per shot. 1 for most guns; a shotgun fires a fan of pellets. */
	UPROPERTY(EditAnywhere, Category = "Weapon|Firing", meta = (ClampMin = "1"))
	int32 PelletCount = 1;

	/** Shotgun pellets fly this far and then vanish (0 = normal range). */
	UPROPERTY(EditAnywhere, Category = "Weapon|Firing")
	float MaxRange = 0.f;

	/** If above 0, each bullet explodes on impact with this radius (rocket launcher). */
	UPROPERTY(EditAnywhere, Category = "Weapon|Firing")
	float ExplosionRadius = 0.f;

	UPROPERTY(EditAnywhere, Category = "Weapon|Firing")
	float ExplosionDamage = 0.f;

	// --- Ammo ---------------------------------------------------------------
	/** Primaries: shots per magazine (reserve ammo is infinite). */
	UPROPERTY(EditAnywhere, Category = "Weapon|Ammo", meta = (ClampMin = "1"))
	int32 MagazineSize = 30;

	UPROPERTY(EditAnywhere, Category = "Weapon|Ammo")
	float ReloadTime = 1.4f;

	/** Heavy pickups are temporary: they never reload, and Kade switches back to his primary when the ammo runs out. */
	UPROPERTY(EditAnywhere, Category = "Weapon|Ammo")
	bool bIsHeavy = false;

	/** Total shots a heavy pickup comes with. */
	UPROPERTY(EditAnywhere, Category = "Weapon|Ammo", meta = (EditCondition = "bIsHeavy"))
	int32 HeavyAmmo = 60;

	// --- Look ---------------------------------------------------------------
	UPROPERTY(EditAnywhere, Category = "Weapon|Visual")
	FLinearColor TracerColor = FLinearColor(1.f, 0.85f, 0.2f);

	/** Bullet size (1 = rifle tracer). */
	UPROPERTY(EditAnywhere, Category = "Weapon|Visual")
	float BulletSize = 1.f;

	/** Greybox gun body: scale of a 100 cm cube. Length is X. */
	UPROPERTY(EditAnywhere, Category = "Weapon|Visual")
	FVector GunScale = FVector(0.7f, 0.1f, 0.12f);

	UPROPERTY(EditAnywhere, Category = "Weapon|Visual")
	FLinearColor GunColor = FLinearColor(0.1f, 0.1f, 0.1f);

	/** Real gun mesh (e.g. the UE template's SM_Rifle). If set, it replaces the greybox cube above. */
	UPROPERTY(EditAnywhere, Category = "Weapon|Visual")
	TObjectPtr<UStaticMesh> GunModel;

	/** Places GunModel relative to the grip, which is the aim pivot in Kade's hand. +X = aim direction.
	 *  The template rifle points along +Y, so it needs Yaw -90. */
	UPROPERTY(EditAnywhere, Category = "Weapon|Visual", meta = (EditCondition = "GunModel != nullptr"))
	FTransform GunModelTransform = FTransform(FRotator(0.f, -90.f, 0.f));

	/** Grip-to-muzzle distance of GunModel in cm (where bullets appear and barrel mods attach). */
	UPROPERTY(EditAnywhere, Category = "Weapon|Visual", meta = (EditCondition = "GunModel != nullptr"))
	float GunModelLength = 52.f;

	/** Niagara muzzle flash played on every shot (e.g. one from NW_MuzzleFX). Null = the old greybox flash ball. */
	UPROPERTY(EditAnywhere, Category = "Weapon|Visual")
	TObjectPtr<UNiagaraSystem> MuzzleFlash;

	/** Size of MuzzleFlash (1 = as authored). */
	UPROPERTY(EditAnywhere, Category = "Weapon|Visual", meta = (EditCondition = "MuzzleFlash != nullptr"))
	float MuzzleFlashScale = 1.f;

	/** Which bullet class to spawn (BP_IronProjectile). Null = the C++ class. */
	UPROPERTY(EditAnywhere, Category = "Weapon|Visual")
	TSubclassOf<AIronProjectile> ProjectileClass;

	/** Fireball used when bullets explode (BP_IronExplosion). Null = the C++ class. */
	UPROPERTY(EditAnywhere, Category = "Weapon|Visual")
	TSubclassOf<AIronExplosion> ExplosionClass;

	// --- Workbench ----------------------------------------------------------
	/** Mods that fit the Barrel slot (2 per GDD, so it is a choice, not an upgrade). Empty for heavy weapons. */
	UPROPERTY(EditAnywhere, Category = "Weapon|Mods")
	TArray<TObjectPtr<UIronWeaponMod>> BarrelMods;

	UPROPERTY(EditAnywhere, Category = "Weapon|Mods")
	TArray<TObjectPtr<UIronWeaponMod>> MagazineMods;

	/** Length of the gun from the grip to the muzzle, used for where bullets appear. */
	float GetMuzzleLength() const { return (GunModel ? GunModelLength : GunScale.X * 100.f) + 5.f; }
};
