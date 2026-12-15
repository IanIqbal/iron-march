// Iron March - when Kade walks into this box, a wave of Conscripts runs in.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EnemySpawnTrigger.generated.h"

class UBoxComponent;
class AConscriptCharacter;
class AEnemyBarracks;

/**
 * Place it in the level, move the diamond-shaped spawn point widgets (usually just off-screen),
 * and set how many enemies come. Fires once.
 *
 * Lock zone (GDD: "the camera holds until a wave is cleared"): with bLockArena on, Kade can't leave
 * the arena (LockLeft..LockRight around this trigger) until every enemy of this wave is dead.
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

	/** Mixed waves: enemy N uses EnemySequence[N % length] (e.g. Conscript, Conscript, Grenadier).
	 *  Empty = every enemy is ConscriptClass. */
	UPROPERTY(EditAnywhere, Category = "Wave")
	TArray<TSubclassOf<AConscriptCharacter>> EnemySequence;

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

	/** Optional: enemies march out of these barracks (taking turns) instead of appearing at the Spawn Points.
	 *  The wave then starts when Kade comes near a barracks (its Activation Distance), not at this box;
	 *  the box only engages the lock zone. Doors open and lamps flash before the first one comes out. */
	UPROPERTY(EditInstanceOnly, Category = "Wave")
	TArray<TObjectPtr<AEnemyBarracks>> SpawnFrom;

	/** Enemies already standing in the level (guards) that also count for the lock zone:
	 *  the arena stays locked until these are dead too. */
	UPROPERTY(EditInstanceOnly, Category = "Lock Zone")
	TArray<TObjectPtr<AConscriptCharacter>> PlacedEnemies;

	/** Starts spawning this wave (once). Called by the box, or by a barracks when Kade comes near. */
	void StartWave();

	// --- Lock zone ------------------------------------------------------------
	UPROPERTY(EditAnywhere, Category = "Lock Zone")
	bool bLockArena = false;

	/** Arena edges, as X distances from this trigger (left is negative). */
	UPROPERTY(EditAnywhere, Category = "Lock Zone", meta = (EditCondition = "bLockArena"))
	float LockLeft = -900.f;

	UPROPERTY(EditAnywhere, Category = "Lock Zone", meta = (EditCondition = "bLockArena"))
	float LockRight = 900.f;

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	void SpawnNext();

	/** Counts down the wave; unlocks the arena when the last enemy is gone. */
	UFUNCTION()
	void HandleEnemyDeath(AController* Killer);

	void TryUnlock();

	UPROPERTY(VisibleAnywhere, Category = "Wave")
	TObjectPtr<UBoxComponent> Trigger;

	bool bWaveStarted = false;
	bool bLockEngaged = false;
	int32 SpawnedCount = 0;
	int32 AliveCount = 0;
	bool bLocked = false;
	FTimerHandle SpawnTimer;
};
