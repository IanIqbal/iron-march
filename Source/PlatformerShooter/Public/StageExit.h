// Iron March - end of a stage: carry the loadout over and load the next one.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "StageExit.generated.h"

class UBoxComponent;
class UIronStoryData;

/**
 * Invisible box at the far right of a stage. Kade walks in: "STAGE CLEAR", a short pause, then the
 * story panels (if any) on the frontend level, then the next stage.
 */
UCLASS()
class PLATFORMERSHOOTER_API AStageExit : public AActor
{
	GENERATED_BODY()

public:
	AStageExit();

	/** The level to load. Empty + StoryAfter = the ending (panels, then the main menu). */
	UPROPERTY(EditAnywhere, Category = "Stage Exit")
	TSoftObjectPtr<UWorld> NextLevel;

	/** Graphic-novel panels shown before NextLevel (e.g. DA_Story_AfterStage1). */
	UPROPERTY(EditAnywhere, Category = "Stage Exit")
	TObjectPtr<UIronStoryData> StoryAfter;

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
