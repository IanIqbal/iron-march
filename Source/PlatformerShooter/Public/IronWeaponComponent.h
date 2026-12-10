// Iron March - Kade's guns: the primary with its mods, a temporary heavy pickup, firing and reloading.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "IronMarchGameInstance.h"
#include "IronWeaponData.h"
#include "IronWeaponComponent.generated.h"

class UStaticMesh;
class UStaticMeshComponent;

/**
 * Keeps all weapon logic out of KadeCharacter.
 * Kade tells it each frame whether the trigger is held and where he aims; this component does the rest.
 *
 * Two guns at most:
 *  - Primary (Rifle / SMG / Shotgun): infinite reserve ammo, magazine reloads, moddable.
 *  - Heavy (Launcher / Minigun): picked up, limited ammo, no reload. While held it replaces the primary;
 *    when it runs dry Kade is back on his primary.
 */
UCLASS(ClassGroup = (IronMarch))
class PLATFORMERSHOOTER_API UIronWeaponComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UIronWeaponComponent();

	/** The meshes to reshape when guns and mods change. Call once from the owner's constructor. */
	void SetVisuals(UStaticMeshComponent* InGun, UStaticMeshComponent* InBarrelPart, UStaticMeshComponent* InMagazinePart);

	// --- Primary and mods ---------------------------------------------------
	/** Switches primary. Each gun remembers its own mods. Refills the magazine. */
	void EquipPrimary(UIronWeaponData* Weapon);
	UIronWeaponData* GetPrimary() const { return Primary; }

	/** Fits a mod to the current primary (null = remove whatever is in that slot). */
	void FitMod(EIronModSlot Slot, UIronWeaponMod* Mod);
	UIronWeaponMod* GetFittedMod(EIronModSlot Slot) const;

	const TMap<TObjectPtr<UIronWeaponData>, FIronFittedMods>& GetAllFittedMods() const { return FittedMods; }
	void SetAllFittedMods(const TMap<TObjectPtr<UIronWeaponData>, FIronFittedMods>& Mods);

	// --- Heavy pickup -------------------------------------------------------
	void GiveHeavy(UIronWeaponData* Weapon);
	bool HasHeavy() const { return Heavy != nullptr; }

	// --- Firing -------------------------------------------------------------
	/** Call every frame. Fires as fast as the active gun allows while the trigger is held. */
	void UpdateFiring(float DeltaSeconds, bool bTriggerHeld, const FVector& MuzzleLocation, const FVector& AimDirection);
	void StartReload();
	void StopEverything(); // on death

	// --- Read by the HUD and Kade ------------------------------------------
	/** The gun in Kade's hands right now (the heavy if he has one). */
	UIronWeaponData* GetActiveWeapon() const { return Heavy ? Heavy.Get() : Primary.Get(); }
	int32 GetAmmo() const { return Heavy ? HeavyAmmo : AmmoInMagazine; }
	int32 GetMagazineSize() const;
	bool IsReloading() const { return bReloading; }
	float GetMuzzleLength() const;

private:
	/** The active gun's numbers after mods are applied. */
	struct FStats
	{
		float FireInterval = 0.1f;
		float Damage = 10.f;
		float Spread = 0.f;
		int32 MagazineSize = 1;
		float ReloadTime = 1.f;
	};
	FStats GetActiveStats() const;

	void FireOneShot(const FVector& MuzzleLocation, const FVector& AimDirection);
	void FinishReload();
	void RefreshVisuals();

	UPROPERTY()
	TObjectPtr<UIronWeaponData> Primary;

	UPROPERTY()
	TObjectPtr<UIronWeaponData> Heavy;

	UPROPERTY()
	TMap<TObjectPtr<UIronWeaponData>, FIronFittedMods> FittedMods;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> GunMesh;

	/** The greybox cube GunMesh starts with, restored for weapons that have no GunModel. */
	UPROPERTY()
	TObjectPtr<UStaticMesh> GreyboxGunShape;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> BarrelPartMesh;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> MagazinePartMesh;

	int32 AmmoInMagazine = 0;
	int32 HeavyAmmo = 0;
	float FireCooldown = 0.f;
	bool bReloading = false;
	FTimerHandle ReloadTimer;
};
