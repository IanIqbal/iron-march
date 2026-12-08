// Iron March - medkit: walk over it to heal.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MedkitPickup.generated.h"

class USphereComponent;
class UStaticMeshComponent;

UCLASS()
class PLATFORMERSHOOTER_API AMedkitPickup : public AActor
{
	GENERATED_BODY()

public:
	AMedkitPickup();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, Category = "Medkit")
	float HealAmount = 35.f;

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	void TryPickUp(AActor* Other);

	UPROPERTY(VisibleAnywhere, Category = "Medkit")
	TObjectPtr<USphereComponent> Trigger;

	UPROPERTY(VisibleAnywhere, Category = "Medkit")
	TObjectPtr<UStaticMeshComponent> Box;

	UPROPERTY(VisibleAnywhere, Category = "Medkit")
	TObjectPtr<UStaticMeshComponent> CrossH;

	UPROPERTY(VisibleAnywhere, Category = "Medkit")
	TObjectPtr<UStaticMeshComponent> CrossV;

	float SpinTime = 0.f;
};
