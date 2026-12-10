// Iron March - water / pits: anything that falls in dies.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KillZone.generated.h"

class UBoxComponent;
class UStaticMeshComponent;

/**
 * A box that kills whatever falls into it (Kade or enemies). Used for the sea on the Storm Coast.
 * A flat "water" surface is drawn along the top of the box, so its size is set in one place.
 */
UCLASS()
class PLATFORMERSHOOTER_API AKillZone : public AActor
{
	GENERATED_BODY()

public:
	AKillZone();

	virtual void OnConstruction(const FTransform& Transform) override;

	/** Half size of the deadly box, in cm. The water surface is the top face. */
	UPROPERTY(EditAnywhere, Category = "Kill Zone")
	FVector HalfSize = FVector(400.f, 600.f, 200.f);

	UPROPERTY(EditAnywhere, Category = "Kill Zone")
	FLinearColor WaterColor = FLinearColor(0.02f, 0.06f, 0.08f);

	/** Shown as a toast when Kade dies here. Empty = no message. */
	UPROPERTY(EditAnywhere, Category = "Kill Zone")
	FString DeathMessage = TEXT("LOST AT SEA");

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UPROPERTY(VisibleAnywhere, Category = "Kill Zone")
	TObjectPtr<UBoxComponent> Box;

	UPROPERTY(VisibleAnywhere, Category = "Kill Zone")
	TObjectPtr<UStaticMeshComponent> Water;
};
