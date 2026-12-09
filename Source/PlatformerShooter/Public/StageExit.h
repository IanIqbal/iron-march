// Iron March - end of a stage: carry the loadout over and load the next one.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "StageExit.generated.h"

class UBoxComponent;

/** Invisible box at the far right of a stage. Kade walks in: "STAGE CLEAR", a short pause, next level. */
UCLASS()
class PLATFORMERSHOOTER_API AStageExit : public AActor
{
	GENERATED_BODY()

public:
	AStageExit();

	/** The level to load. Leave empty for the last stage built so far ("to be continued"). */
	UPROPERTY(EditAnywhere, Category = "Stage Exit")
	TSoftObjectPtr<UWorld> NextLevel;

	/** Shown when Kade reaches the exit. */
	UPROPERTY(EditAnywhere, Category = "Stage Exit")
	FString ClearMessage = TEXT("STAGE CLEAR");

	UPROPERTY(EditAnywhere, Category = "Stage Exit")
	float Delay = 2.5f;

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	void LoadNextLevel();

	UPROPERTY(VisibleAnywhere, Category = "Stage Exit")
	TObjectPtr<UBoxComponent> Trigger;

	bool bTriggered = false;
	FTimerHandle LoadTimer;
};
