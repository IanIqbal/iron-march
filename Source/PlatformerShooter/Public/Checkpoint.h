// Iron March - checkpoint: a flag that turns green when Kade runs past. Dying sends him back to the last one.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Checkpoint.generated.h"

class UBoxComponent;
class UStaticMeshComponent;
class AKadeCharacter;

/**
 * Place at floor level. When Kade crosses it, his loadout (scrap, guns, mods, grenades) and this
 * position are stored in the GameInstance. On death the level reloads and he respawns here.
 * Checkpoints only count going forward: one to the left of the saved one does nothing.
 */
UCLASS()
class PLATFORMERSHOOTER_API ACheckpoint : public AActor
{
	GENERATED_BODY()

public:
	ACheckpoint();

	virtual void OnConstruction(const FTransform& Transform) override;

	/** Where Kade reappears, relative to this actor. Defaults to just above the floor here. */
	UPROPERTY(EditAnywhere, Category = "Checkpoint", meta = (MakeEditWidget = true))
	FVector RespawnOffset = FVector(0.f, 0.f, 100.f);

	bool IsActivated() const { return bActivated; }

protected:
	virtual void BeginPlay() override;

	/** Saves Kade's progress here and raises the flag. Subclasses (the workbench) add more. */
	virtual void Activate(AKadeCharacter* Kade);

	/** Stores Kade's current loadout and this respawn point. */
	void SaveProgress(AKadeCharacter* Kade) const;

	void SetFlagRaised(bool bRaised);

	UFUNCTION()
	void HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UPROPERTY(VisibleAnywhere, Category = "Checkpoint")
	TObjectPtr<UBoxComponent> Trigger;

	UPROPERTY(VisibleAnywhere, Category = "Checkpoint")
	TObjectPtr<USceneComponent> Base;

	UPROPERTY(VisibleAnywhere, Category = "Checkpoint")
	TObjectPtr<UStaticMeshComponent> Pole;

	UPROPERTY(VisibleAnywhere, Category = "Checkpoint")
	TObjectPtr<UStaticMeshComponent> Flag;

	/** The message the HUD flashes when this is reached. */
	FString ReachedMessage = TEXT("CHECKPOINT");

	bool bActivated = false;
};
