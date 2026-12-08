// Iron March - Conscript: the basic Directorate rifleman.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "ConscriptCharacter.generated.h"

class UStaticMeshComponent;
class UHealthComponent;

/**
 * The enemy's body: movement, health, gun and visuals.
 * The decisions (when to walk, when to shoot) live in AConscriptAIController.
 */
UCLASS()
class PLATFORMERSHOOTER_API AConscriptCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AConscriptCharacter();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;

	/** Points the gun. Direction should already be snapped to 8 ways. */
	void SetAimDirection(const FVector& Direction);
	FVector GetAimDirection() const { return AimDirection; }

	/** Turns the body to face right (+1) or left (-1). */
	void FaceDirection(float Sign);

	/** Shows the "about to shoot" warning (the gun glows red). */
	void SetTelegraph(bool bOn);

	/** Fires one bullet along the aim direction. */
	void FireShot();

	FVector GetMuzzleLocation() const;
	bool IsDead() const;

	/** If true, this Conscript kneels and fires low shots that Kade has to jump over. */
	UPROPERTY(EditAnywhere, Category = "Conscript")
	bool bFiresLow = false;

	UPROPERTY(EditDefaultsOnly, Category = "Conscript")
	float BulletDamage = 8.f;

	UPROPERTY(EditDefaultsOnly, Category = "Conscript")
	float BulletSpeed = 1800.f; // slow enough to see and dodge

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleDeath(AController* Killer);

	UPROPERTY(VisibleAnywhere, Category = "Conscript")
	TObjectPtr<UHealthComponent> Health;

	UPROPERTY(VisibleAnywhere, Category = "Visual")
	TObjectPtr<UStaticMeshComponent> BodyMesh;

	UPROPERTY(VisibleAnywhere, Category = "Visual")
	TObjectPtr<UStaticMeshComponent> HeadMesh;

	UPROPERTY(VisibleAnywhere, Category = "Visual")
	TObjectPtr<USceneComponent> AimPivot;

	UPROPERTY(VisibleAnywhere, Category = "Visual")
	TObjectPtr<UStaticMeshComponent> GunMesh;

	FVector AimDirection = FVector(-1.f, 0.f, 0.f);
	float DeathTime = 0.f;
};
