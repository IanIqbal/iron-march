// Iron March - Conscript: the basic Directorate rifleman.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "ConscriptCharacter.generated.h"

class UStaticMeshComponent;
class UHealthComponent;
class AIronProjectile;
class AScrapPickup;

/**
 * The enemy's body: movement, health, gun and visuals.
 * The decisions (when to walk, when to shoot) live in AConscriptAIController, which reads the
 * "Conscript|AI" numbers below. That way the Grenadier and Sniper (subclasses) and their Blueprints
 * can share one brain and just change the numbers.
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
	virtual void SetTelegraph(bool bOn);

	/** One attack: a bullet for Conscripts and Snipers, a lobbed grenade for Grenadiers. */
	virtual void FireShot();

	FVector GetMuzzleLocation() const;
	bool IsDead() const;
	UHealthComponent* GetHealth() const { return Health; }

	/** If true, this Conscript kneels and fires low shots that Kade has to jump over. */
	UPROPERTY(EditAnywhere, Category = "Conscript")
	bool bFiresLow = false;

	/** Whether a spawn trigger may turn this enemy into a kneeling low-shooter. */
	UPROPERTY(EditDefaultsOnly, Category = "Conscript")
	bool bCanFireLow = true;

	UPROPERTY(EditDefaultsOnly, Category = "Conscript")
	float BulletDamage = 6.f;

	UPROPERTY(EditDefaultsOnly, Category = "Conscript")
	float BulletSpeed = 1800.f; // slow enough to see and dodge

	/** Size of the enemy bullet (1 = rifle tracer). Bigger = easier to read. */
	UPROPERTY(EditDefaultsOnly, Category = "Conscript")
	float BulletSize = 1.6f;

	/** If false, Conscripts walk through each other (and through Kade), so a group never piles up. */
	UPROPERTY(EditDefaultsOnly, Category = "Conscript")
	bool bBlocksOtherCharacters = false;

	/** Distance from the shoulder to the gun's muzzle, where bullets appear. */
	UPROPERTY(EditDefaultsOnly, Category = "Conscript")
	float MuzzleLength = 75.f;

	/** Which bullet class this Conscript fires (set to BP_IronProjectile in BP_Conscript). */
	UPROPERTY(EditDefaultsOnly, Category = "Conscript")
	TSubclassOf<AIronProjectile> ProjectileClass;

	// --- Loot ----------------------------------------------------------------
	/** Scrap dropped on death (the workbench currency). Null class = no drop. */
	UPROPERTY(EditDefaultsOnly, Category = "Conscript|Loot")
	TSubclassOf<AScrapPickup> ScrapClass;

	UPROPERTY(EditDefaultsOnly, Category = "Conscript|Loot")
	int32 ScrapValue = 10;

	// --- Look ----------------------------------------------------------------
	UPROPERTY(EditDefaultsOnly, Category = "Conscript|Look")
	FLinearColor UniformColor = FLinearColor(0.28f, 0.32f, 0.12f);

	UPROPERTY(EditDefaultsOnly, Category = "Conscript|Look")
	FLinearColor BeretColor = FLinearColor(0.55f, 0.06f, 0.04f);

	/** Greybox gun: scale of a 100 cm cube (X = length). */
	UPROPERTY(EditDefaultsOnly, Category = "Conscript|Look")
	FVector GunScale = FVector(0.7f, 0.1f, 0.12f);

	// --- AI tuning (read by AConscriptAIController) ---------------------------
	/** Only attacks within this horizontal distance (roughly half a screen, so nobody shoots from off-screen). */
	UPROPERTY(EditDefaultsOnly, Category = "Conscript|AI")
	float FireRange = 1300.f;

	/** How long the red warning shows before the attack. */
	UPROPERTY(EditDefaultsOnly, Category = "Conscript|AI")
	float WarnTime = 0.5f;

	/** If 0 or more, the aim keeps following Kade during the warning and only locks for the last AimLockTime seconds.
	 *  Below 0 = aim locks as soon as the warning starts (Conscripts). */
	UPROPERTY(EditDefaultsOnly, Category = "Conscript|AI")
	float AimLockTime = -1.f;

	UPROPERTY(EditDefaultsOnly, Category = "Conscript|AI", meta = (ClampMin = "1"))
	int32 BurstCount = 3;

	UPROPERTY(EditDefaultsOnly, Category = "Conscript|AI")
	float ShotInterval = 0.15f;

	UPROPERTY(EditDefaultsOnly, Category = "Conscript|AI")
	float CooldownMin = 1.3f;

	UPROPERTY(EditDefaultsOnly, Category = "Conscript|AI")
	float CooldownMax = 2.4f;

	/** Each enemy stops at a random distance between these, so a group spreads out. */
	UPROPERTY(EditDefaultsOnly, Category = "Conscript|AI")
	float PreferredRangeMin = 550.f;

	UPROPERTY(EditDefaultsOnly, Category = "Conscript|AI")
	float PreferredRangeMax = 1000.f;

	/** Never walks; stays where it was placed (Snipers on rooftops). */
	UPROPERTY(EditAnywhere, Category = "Conscript|AI")
	bool bHoldsPosition = false;

	/** Aim in 8 directions like Kade (readable). Snipers aim freely. */
	UPROPERTY(EditDefaultsOnly, Category = "Conscript|AI")
	bool bSnapAimToEightWay = true;

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	virtual void HandleDeath(AController* Killer);

	/** Parts that fall over with the body when this Conscript dies. */
	TArray<UStaticMeshComponent*> DeathAttachedParts() const;

	void DropScrap();

	/** Seconds the warning has been showing (0 when off). */
	float TelegraphTime = 0.f;
	bool bTelegraphOn = false;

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

private:
	FVector AimDirection = FVector(-1.f, 0.f, 0.f);
	float DeathTime = 0.f;
};
