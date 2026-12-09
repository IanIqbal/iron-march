// Iron March - seamless cutaway interiors: walk in, the front wall fades, the camera eases closer.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InteriorVolume.generated.h"

class UBoxComponent;
class UMaterialInstanceDynamic;

/**
 * Covers the inside of one building. The building's front wall ("facade") stands between the camera and
 * the play plane; when Kade is inside, the facade dithers away so you can see in. No loading, no cut.
 *
 * Setup: give the facade meshes a material based on M_IronGreyboxFade (it has a "Fade" parameter),
 * then add those actors to FacadeActors and size the box to the room.
 */
UCLASS()
class PLATFORMERSHOOTER_API AInteriorVolume : public AActor
{
	GENERATED_BODY()

public:
	AInteriorVolume();

	virtual void Tick(float DeltaSeconds) override;

	/** The front walls / roof pieces to fade out while Kade is inside. */
	UPROPERTY(EditInstanceOnly, Category = "Interior")
	TArray<TObjectPtr<AActor>> FacadeActors;

	/** Camera distance inside (normal is 1800): a little closer makes small rooms feel cosy, not cramped. */
	UPROPERTY(EditAnywhere, Category = "Interior")
	float InteriorCameraDistance = 1350.f;

	/** Fade amount per second (2 = half a second to fully fade). */
	UPROPERTY(EditAnywhere, Category = "Interior")
	float FadeSpeed = 3.f;

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void HandleEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	UPROPERTY(VisibleAnywhere, Category = "Interior")
	TObjectPtr<UBoxComponent> Area;

	/** One dynamic material per facade mesh, so we can drive the "Fade" parameter. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> FacadeMaterials;

	float Fade = 0.f;       // 0 = wall solid, 1 = wall gone
	float TargetFade = 0.f;
};
