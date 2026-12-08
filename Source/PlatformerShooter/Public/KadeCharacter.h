// Iron March - Sgt. Jonah "Mule" Kade, the player character.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "KadeCharacter.generated.h"

class UCameraComponent;
class USpringArmComponent;
class UStaticMeshComponent;
class UHealthComponent;
class UInputAction;
class UInputMappingContext;
class AIronProjectile;
class AIronGrenade;
struct FInputActionValue;

/**
 * Kade: movement, 8-way shooting, grenades, health and the side-on camera.
 * Week 1 has one weapon (the Rifle); the workbench and other weapons come in Week 2.
 */
UCLASS()
class PLATFORMERSHOOTER_API AKadeCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AKadeCharacter();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	// --- Read by the HUD ---------------------------------------------------
	UHealthComponent* GetHealth() const { return Health; }
	int32 GetAmmoInMagazine() const { return AmmoInMagazine; }
	int32 GetMagazineSize() const { return MagazineSize; }
	int32 GetGrenades() const { return Grenades; }
	bool IsReloading() const { return bReloading; }
	bool IsDead() const;
	FVector GetAimDirection() const { return AimDirection; }
	FVector GetMuzzleLocation() const;

	// --- Camera ------------------------------------------------------------
	UPROPERTY(EditDefaultsOnly, Category = "Iron March|Camera")
	float CameraDistance = 1800.f;

	/** How far ahead of Kade the camera looks, so you see more of where you're going. */
	UPROPERTY(EditDefaultsOnly, Category = "Iron March|Camera")
	float LookAheadDistance = 300.f;

	UPROPERTY(EditDefaultsOnly, Category = "Iron March|Camera")
	float LookAheadSpeed = 3.f;

	// --- Rifle (prototype numbers from the GDD; tune freely) --------------
	UPROPERTY(EditDefaultsOnly, Category = "Iron March|Rifle")
	float FireInterval = 0.11f; // seconds between shots while holding fire

	UPROPERTY(EditDefaultsOnly, Category = "Iron March|Rifle")
	float BulletDamage = 20.f;

	UPROPERTY(EditDefaultsOnly, Category = "Iron March|Rifle")
	float BulletSpeed = 5000.f;

	UPROPERTY(EditDefaultsOnly, Category = "Iron March|Rifle")
	float SpreadDegrees = 2.f;

	UPROPERTY(EditDefaultsOnly, Category = "Iron March|Rifle")
	int32 MagazineSize = 30;

	UPROPERTY(EditDefaultsOnly, Category = "Iron March|Rifle")
	float ReloadTime = 1.4f;

	/** Which bullet class the rifle fires (set to BP_IronProjectile in BP_Kade). */
	UPROPERTY(EditDefaultsOnly, Category = "Iron March|Rifle")
	TSubclassOf<AIronProjectile> ProjectileClass;

	// --- Grenades ----------------------------------------------------------
	UPROPERTY(EditDefaultsOnly, Category = "Iron March|Grenades")
	int32 StartingGrenades = 3;

	UPROPERTY(EditDefaultsOnly, Category = "Iron March|Grenades")
	float ThrowSpeed = 1100.f;

	UPROPERTY(EditDefaultsOnly, Category = "Iron March|Grenades")
	float ThrowCooldown = 0.6f;

	/** Which grenade class Kade throws (set to BP_IronGrenade in BP_Kade). */
	UPROPERTY(EditDefaultsOnly, Category = "Iron March|Grenades")
	TSubclassOf<AIronGrenade> GrenadeClass;

	// --- Input (Enhanced Input assets in /Game/IronMarch/Input) -----------
	// Keys are bound inside IMC_IronMarch; open it to see or change the full control list.
	// Each action here is wired to a handler in SetupPlayerInputComponent.

	/** Maps every key and button to the actions below. */
	UPROPERTY(EditDefaultsOnly, Category = "Iron March|Input")
	TObjectPtr<UInputMappingContext> InputMapping;

	UPROPERTY(EditDefaultsOnly, Category = "Iron March|Input")
	TObjectPtr<UInputAction> MoveAction;    // 2D: X = left/right, Y = aim up/down

	UPROPERTY(EditDefaultsOnly, Category = "Iron March|Input")
	TObjectPtr<UInputAction> AimAction;     // 2D: right stick (the mouse is handled by the player controller)

	UPROPERTY(EditDefaultsOnly, Category = "Iron March|Input")
	TObjectPtr<UInputAction> JumpAction;

	UPROPERTY(EditDefaultsOnly, Category = "Iron March|Input")
	TObjectPtr<UInputAction> CrouchAction;

	UPROPERTY(EditDefaultsOnly, Category = "Iron March|Input")
	TObjectPtr<UInputAction> FireAction;

	UPROPERTY(EditDefaultsOnly, Category = "Iron March|Input")
	TObjectPtr<UInputAction> GrenadeAction;

	UPROPERTY(EditDefaultsOnly, Category = "Iron March|Input")
	TObjectPtr<UInputAction> ReloadAction;

	UPROPERTY(EditDefaultsOnly, Category = "Iron March|Input")
	TObjectPtr<UInputAction> AimLockAction;

protected:
	virtual void BeginPlay() override;

private:
	// --- Input handlers ----------------------------------------------------
	void OnMove(const FInputActionValue& Value);
	void OnAimStick(const FInputActionValue& Value);
	void OnJumpPressed();
	void OnJumpReleased();
	void OnCrouchPressed();
	void OnCrouchReleased();
	void OnFirePressed();
	void OnFireReleased();
	void OnGrenadePressed();
	void OnReloadPressed();
	void OnAimLockPressed();
	void OnAimLockReleased();

	// --- Gameplay ----------------------------------------------------------
	void UpdateAim();
	void UpdateMovement();
	void UpdateCamera(float DeltaSeconds);
	void UpdateBodyPose();
	void UpdateFiring(float DeltaSeconds);
	void FireOneShot();
	void StartReload();
	void FinishReload();

	UFUNCTION()
	void HandleDeath(AController* Killer);

	/** Parts that fall over with the body when Kade dies. */
	TArray<UStaticMeshComponent*> DeathAttachedParts() const;

	// --- Components --------------------------------------------------------
	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(VisibleAnywhere, Category = "Health")
	TObjectPtr<UHealthComponent> Health;

	UPROPERTY(VisibleAnywhere, Category = "Visual")
	TObjectPtr<UStaticMeshComponent> BodyMesh;

	UPROPERTY(VisibleAnywhere, Category = "Visual")
	TObjectPtr<UStaticMeshComponent> HeadMesh;

	UPROPERTY(VisibleAnywhere, Category = "Visual")
	TObjectPtr<UStaticMeshComponent> HeadbandMesh;

	/** Rotates to point the gun in the aim direction. */
	UPROPERTY(VisibleAnywhere, Category = "Visual")
	TObjectPtr<USceneComponent> AimPivot;

	UPROPERTY(VisibleAnywhere, Category = "Visual")
	TObjectPtr<UStaticMeshComponent> GunMesh;

	// --- State -------------------------------------------------------------
	FVector2D MoveInput = FVector2D::ZeroVector;
	FVector2D AimStickInput = FVector2D::ZeroVector;
	FVector AimDirection = FVector(1.f, 0.f, 0.f);
	float Facing = 1.f;           // +1 = facing right, -1 = facing left
	float CurrentLookAhead = 0.f;

	bool bWantsToFire = false;
	bool bCrouchHeld = false;
	bool bAimLocked = false;
	bool bReloading = false;
	float FireCooldown = 0.f;
	float GrenadeCooldown = 0.f;
	int32 AmmoInMagazine = 0;
	int32 Grenades = 0;
	float DeathTime = 0.f;
	FTimerHandle ReloadTimer;
};
