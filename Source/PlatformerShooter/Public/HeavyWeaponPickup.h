// Iron March - a heavy weapon lying on a crate (launcher, minigun). Temporary: lasts until its ammo runs out.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HeavyWeaponPickup.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UIronWeaponData;

/** Place before big fights. Walking over it hands Kade the weapon (replacing any heavy he already has). */
UCLASS()
class PLATFORMERSHOOTER_API AHeavyWeaponPickup : public AActor
{
	GENERATED_BODY()

public:
	AHeavyWeaponPickup();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;

	/** Which heavy weapon (DA_Launcher, DA_Minigun). Its gun shape and colour are shown above the crate. */
	UPROPERTY(EditAnywhere, Category = "Heavy Weapon")
	TObjectPtr<UIronWeaponData> Weapon;

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UPROPERTY(VisibleAnywhere, Category = "Heavy Weapon")
	TObjectPtr<USphereComponent> Trigger;

	UPROPERTY(VisibleAnywhere, Category = "Heavy Weapon")
	TObjectPtr<UStaticMeshComponent> Crate;

	/** A model of the gun, floating and turning above the crate. */
	UPROPERTY(VisibleAnywhere, Category = "Heavy Weapon")
	TObjectPtr<UStaticMeshComponent> GunModel;

	/** Bright stripe so heavy pickups read differently from medkits and scrap. */
	UPROPERTY(VisibleAnywhere, Category = "Heavy Weapon")
	TObjectPtr<UStaticMeshComponent> Stripe;

	float Age = 0.f;
};
