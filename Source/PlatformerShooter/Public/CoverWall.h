// Iron March - a low wall enemies hide behind: crouch to hide, stand up to shoot.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CoverWall.generated.h"

class AConscriptCharacter;
class UBoxComponent;
class UStaticMeshComponent;

/**
 * Place it on the floor, on the play plane. It has two cover spots, one on each side; an enemy
 * always uses the side AWAY from Kade. If Kade jumps over or walks past, the spot stops protecting
 * and the enemy leaves it.
 *
 * Two ways to use it:
 *   - Sandbags on (default): it IS the cover: a 110 cm sandbag wall that blocks bullets and bodies.
 *     A crouching enemy (110 cm tall) is hidden; standing up to shoot exposes him.
 *   - Sandbags off: an invisible marker over cover that is already in the level (a crate, a low wall).
 *     Set Half Width to half that object's length along X so the spots sit just beside it.
 *
 * Each spot holds one enemy at a time.
 */
UCLASS()
class PLATFORMERSHOOTER_API ACoverWall : public AActor
{
	GENERATED_BODY()

public:
	ACoverWall();

	virtual void OnConstruction(const FTransform& Transform) override;

	/** On: build a sandbag wall here. Off: just mark existing cover (no mesh, no collision). */
	UPROPERTY(EditAnywhere, Category = "Cover")
	bool bShowSandbags = true;

	/** Half the cover's length along X (the sandbags, or the crate/wall you are marking). */
	UPROPERTY(EditAnywhere, Category = "Cover", meta = (ClampMin = "20"))
	float HalfWidth = 60.f;

	/**
	 * Finds the best free cover spot for an enemy: on Kade's far side of a wall, between
	 * MinDistance and MaxDistance from Kade, no further than MaxTravel from the enemy, and not past Kade.
	 * Returns the closest one (or null). OutSide is +1 for the right-hand spot, -1 for the left.
	 */
	static ACoverWall* FindCover(const AConscriptCharacter* Enemy, float PlayerX, float MaxTravel,
		float MinDistance, float MaxDistance, int32& OutSide);

	/** Where an enemy stands to use the spot on this Side (+1 right, -1 left). */
	float GetSpotX(int32 Side) const;

	/** True while the wall is between Kade and the spot on this Side. */
	bool Protects(int32 Side, float PlayerX) const;

	/** Reserves the spot. Fails if someone (alive) already has it. */
	bool Claim(AConscriptCharacter* Enemy, int32 Side);

	/** Frees whatever spot this enemy holds here. */
	void Release(const AConscriptCharacter* Enemy);

private:
	bool IsSpotFree(int32 Side, const AConscriptCharacter* Asker) const;
	static int32 SpotIndex(int32 Side) { return Side > 0 ? 1 : 0; }

	UPROPERTY(VisibleAnywhere, Category = "Cover")
	TObjectPtr<USceneComponent> Base;

	/** The solid part: blocks bullets (WorldStatic) and bodies. Also shows the cover's size in the editor. */
	UPROPERTY(VisibleAnywhere, Category = "Cover")
	TObjectPtr<UBoxComponent> Blocker;

	UPROPERTY(VisibleAnywhere, Category = "Cover")
	TObjectPtr<UStaticMeshComponent> BagsLow;

	UPROPERTY(VisibleAnywhere, Category = "Cover")
	TObjectPtr<UStaticMeshComponent> BagsHigh;

	/** Who is using each spot: [0] = left, [1] = right. */
	TWeakObjectPtr<AConscriptCharacter> Occupants[2];
};
