// Iron March - a barracks behind the play plane that enemy waves march out of.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EnemyBarracks.generated.h"

class AConscriptCharacter;
class AEnemySpawnTrigger;
class UStaticMeshComponent;

/**
 * Place it on the floor, ON the play plane (its origin is where enemies join the fight); the building
 * itself sits behind the plane with its door facing the camera.
 * Point an EnemySpawnTrigger's "Spawn From" list at it. That wave then starts when Kade comes within
 * ActivationDistance of the barracks (not when he crosses the trigger box).
 *
 * What the player sees:
 *   1. Alert:   the shutter rolls up and the red lamp over the door flashes (the warning).
 *   2. March:   each enemy appears inside, out of sight, and walks out toward the camera.
 *               While off the play plane he can't shoot and can't be shot.
 *   3. Fight:   on reaching the plane he turns toward Kade and his normal AI takes over.
 *   4. The shutter closes once the wave has finished coming out.
 */
UCLASS()
class PLATFORMERSHOOTER_API AEnemyBarracks : public AActor
{
	GENERATED_BODY()

public:
	AEnemyBarracks();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;

	/** Where enemies appear, inside the building (relative to this actor). Drag it in the viewport. */
	UPROPERTY(EditAnywhere, Category = "Barracks", meta = (MakeEditWidget = true))
	FVector InsidePoint = FVector(0.f, -420.f, 100.f);

	/** How fast enemies walk out (cm/s). Their normal walk is 280; slower reads as a march. */
	UPROPERTY(EditAnywhere, Category = "Barracks", meta = (ClampMin = "50"))
	float ExitSpeed = 220.f;

	/** The waves listed against this barracks start when Kade is this close (along X). */
	UPROPERTY(EditAnywhere, Category = "Barracks", meta = (ClampMin = "100"))
	float ActivationDistance = 1300.f;

	/** Seconds of door-open and flashing lamp before the first enemy comes out. */
	UPROPERTY(EditAnywhere, Category = "Barracks", meta = (ClampMin = "0"))
	float WarningTime = 0.6f;

	/** Starts the warning: shutter up, lamp flashing. Safe to call more than once. */
	void Alert();

	/** Spawns an enemy inside and walks it out. Returns it (already possessed by its AI), or null. */
	AConscriptCharacter* SpawnEnemy(TSubclassOf<AConscriptCharacter> EnemyClass);

	/** No more enemies are coming: close the shutter once the last one is out. */
	void EndWave();

	/** A wave that spawns from here: it starts when Kade comes within ActivationDistance. */
	void RegisterWave(AEnemySpawnTrigger* Wave);

private:
	/** An enemy on his way out of the door. */
	struct FMarcher
	{
		TWeakObjectPtr<AConscriptCharacter> Enemy;
		float NormalWalkSpeed = 0.f;
		float Time = 0.f;
	};

	void UpdateMarcher(FMarcher& Marcher, float DeltaSeconds, bool& bOutDone);
	void ReleaseToAI(FMarcher& Marcher);

	// --- Greybox building (behind the play plane) ---
	UPROPERTY(VisibleAnywhere, Category = "Barracks")
	TObjectPtr<USceneComponent> Base;

	/** The ground from inside the building to the play plane, so marchers always have a floor. */
	UPROPERTY(VisibleAnywhere, Category = "Barracks")
	TObjectPtr<UStaticMeshComponent> Floor;

	UPROPERTY(VisibleAnywhere, Category = "Barracks")
	TObjectPtr<UStaticMeshComponent> BackWall;

	UPROPERTY(VisibleAnywhere, Category = "Barracks")
	TObjectPtr<UStaticMeshComponent> SideWallLeft;

	UPROPERTY(VisibleAnywhere, Category = "Barracks")
	TObjectPtr<UStaticMeshComponent> SideWallRight;

	UPROPERTY(VisibleAnywhere, Category = "Barracks")
	TObjectPtr<UStaticMeshComponent> FrontWallLeft;

	UPROPERTY(VisibleAnywhere, Category = "Barracks")
	TObjectPtr<UStaticMeshComponent> FrontWallRight;

	UPROPERTY(VisibleAnywhere, Category = "Barracks")
	TObjectPtr<UStaticMeshComponent> Lintel;

	UPROPERTY(VisibleAnywhere, Category = "Barracks")
	TObjectPtr<UStaticMeshComponent> Roof;

	/** Dark doorway behind the shutter, so the inside reads as "inside". */
	UPROPERTY(VisibleAnywhere, Category = "Barracks")
	TObjectPtr<UStaticMeshComponent> Doorway;

	/** Rolling steel shutter: slides up into the lintel to open. */
	UPROPERTY(VisibleAnywhere, Category = "Barracks")
	TObjectPtr<UStaticMeshComponent> Shutter;

	/** Red warning lamp over the door: flashes while the barracks is active. */
	UPROPERTY(VisibleAnywhere, Category = "Barracks")
	TObjectPtr<UStaticMeshComponent> Lamp;

	// --- State ---
	TArray<TWeakObjectPtr<AEnemySpawnTrigger>> Waves;
	bool bProximityTriggered = false;
	TArray<FMarcher> Marchers;
	bool bActive = false;     // shutter open, lamp flashing
	bool bWaveEnding = false; // close once the marchers are out
	float DoorAlpha = 0.f;    // 0 = shut, 1 = fully open
	float LampTime = 0.f;
};
