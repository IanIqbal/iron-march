// Iron March - scrap: the only currency, spent on weapon mods at the workbench.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ScrapPickup.generated.h"

class USphereComponent;
class UStaticMeshComponent;

/**
 * Dropped by enemies (and placed by hand in interiors). Spins, and slides toward Kade
 * when he is close, so collecting it never interrupts the forward march.
 */
UCLASS()
class PLATFORMERSHOOTER_API AScrapPickup : public AActor
{
	GENERATED_BODY()

public:
	AScrapPickup();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, Category = "Scrap", meta = (ClampMin = "1"))
	int32 Value = 10;

	/** Within this distance the scrap flies to Kade. */
	UPROPERTY(EditAnywhere, Category = "Scrap")
	float MagnetRadius = 260.f;

	UPROPERTY(EditAnywhere, Category = "Scrap")
	float MagnetSpeed = 1400.f;

	/** Uncollected scrap disappears after this many seconds (0 = never). Placed scrap should use 0. */
	UPROPERTY(EditAnywhere, Category = "Scrap")
	float DespawnTime = 0.f;

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UPROPERTY(VisibleAnywhere, Category = "Scrap")
	TObjectPtr<USphereComponent> Trigger;

	/** A flat metal "cog": a squashed cylinder with a smaller hub on the front. */
	UPROPERTY(VisibleAnywhere, Category = "Scrap")
	TObjectPtr<UStaticMeshComponent> Cog;

	UPROPERTY(VisibleAnywhere, Category = "Scrap")
	TObjectPtr<UStaticMeshComponent> Hub;

	float Age = 0.f;
};
