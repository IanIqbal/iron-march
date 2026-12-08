// Iron March - when Kade walks into this box, a wave of Conscripts runs in.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EnemySpawnTrigger.generated.h"

class UBoxComponent;
class AConscriptCharacter;

/**
 * Place it in the level, move the diamond-shaped spawn point widgets (usually just off-screen),
 * and set how many enemies come. Fires once.
 */
UCLASS()
class PLATFORMERSHOOTER_API AEnemySpawnTrigger : public AActor
{
	GENERATED_BODY()

public:
	AEnemySpawnTrigger();

	/** Which enemy to spawn (set to BP_Conscript in BP_EnemySpawnTrigger; override per trigger for other enemy types). */
	UPROPERTY(EditAnywhere, Category = "Wave")
	TSubclassOf<AConscriptCharacter> ConscriptClass;

	UPROPERTY(EditAnywhere, Category = "Wave", meta = (ClampMin = "1"))
	int32 EnemyCount = 4;

	/** Seconds between each enemy appearing. */
	UPROPERTY(EditAnywhere, Category = "Wave")
	float SpawnInterval = 0.8f;

	/** Chance (0-1) that each enemy is a kneeling low-shooter you must jump over. */
	UPROPERTY(EditAnywhere, Category = "Wave", meta = (ClampMin = "0", ClampMax = "1"))
	float LowShooterChance = 0.25f;

	/** Where enemies appear, relative to this actor. Used in turn. Drag them in the viewport. */
	UPROPERTY(EditAnywhere, Category = "Wave", meta = (MakeEditWidget = true))
	TArray<FVector> SpawnPoints;

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	void SpawnNext();

	UPROPERTY(VisibleAnywhere, Category = "Wave")
	TObjectPtr<UBoxComponent> Trigger;

	bool bTriggered = false;
	int32 SpawnedCount = 0;
	FTimerHandle SpawnTimer;
};
