// Iron March - shared types and small helpers used by every gameplay class.

#pragma once

#include "CoreMinimal.h"
#include "IronMarchTypes.generated.h"

class UStaticMeshComponent;
class UNiagaraSystem;
class USceneComponent;

/** Which side an actor fights for. Damage between members of the same team is ignored. */
UENUM(BlueprintType)
enum class EIronTeam : uint8
{
	Neutral, // barrels, props: anyone can hurt them and they hurt anyone
	Player,  // Kade
	Enemy    // the Directorate army
};

/** Basic engine shapes used for greybox visuals (no art yet). */
enum class EIronShape : uint8
{
	Cube,     // 100 x 100 x 100 cm
	Sphere,   // 100 cm diameter
	Cylinder  // 100 cm diameter, 100 cm tall
};

/**
 * The game is played on one 2D plane:
 *   X = right on screen, Z = up, Y = depth (always 0 for gameplay).
 */
namespace IronMarch
{
	/** Rounds a direction in the X/Z plane to the nearest of 8 directions (every 45 degrees). */
	PLATFORMERSHOOTER_API FVector SnapToEightWay(const FVector& Direction);

	/** Rotates a direction in the X/Z plane by Degrees (positive = counter-clockwise on screen). */
	PLATFORMERSHOOTER_API FVector RotateInPlane(const FVector& Direction, float Degrees);

	/**
	 * Creates a greybox mesh component. Call ONLY from an actor constructor.
	 * The mesh has no collision; it is just something to look at.
	 */
	PLATFORMERSHOOTER_API UStaticMeshComponent* CreateShape(UObject* Owner, FName Name, EIronShape Shape,
		USceneComponent* Parent, const FVector& Location, const FVector& Scale);

	/** Gives a greybox mesh a flat colour (uses the "Color" parameter of /Game/IronMarch/Materials/M_IronGreybox). */
	PLATFORMERSHOOTER_API void Paint(UStaticMeshComponent* Mesh, const FLinearColor& Color);

	/**
	 * Plays a one-shot Niagara muzzle flash pointing along Direction. Returns false (and does nothing)
	 * if System is null, so callers can fall back to the greybox flash.
	 */
	PLATFORMERSHOOTER_API bool SpawnMuzzleFlash(const UObject* WorldContext, UNiagaraSystem* System,
		const FVector& Location, const FVector& Direction, float Scale = 1.f);

	/**
	 * The bone of a character's right (or left) hand as it appears on screen. Characters facing left are drawn
	 * mirrored (see UKadeAnimInstance), so there the hand holding the rifle is the "hand_l" bone.
	 */
	PLATFORMERSHOOTER_API FName HandBone(const AActor* Character, bool bRightHand);
}
