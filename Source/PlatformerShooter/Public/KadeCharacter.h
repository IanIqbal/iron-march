// Iron March - Sgt. Jonah "Mule" Kade, the player character.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "IronMarchGameInstance.h"
#include "KadeAnimInstance.h"
#include "KadeCharacter.generated.h"

class UCameraComponent;
class USpringArmComponent;
class UStaticMeshComponent;
class UHealthComponent;
class UInputAction;
class UInputMappingContext;
class UIronWeaponComponent;
class UIronWeaponData;
class UIronWeaponMod;
class AIronGrenade;
class AWorkbench;
struct FInputActionValue;

/**
 * Kade: movement, 360-degree aim (mouse / right stick), grenades, health, scrap and the side-on camera.
 * Guns live in UIronWeaponComponent (primary + mods + heavy pickup); this class tells it when to fire.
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
	UIronWeaponComponent* GetWeapon() const { return Weapon; }
	int32 GetGrenades() const { return Grenades; }
	int32 GetScrap() const { return Scrap; }
	bool IsDead() const;
	bool IsArenaLocked() const { return bArenaLocked; }
	FVector GetAimDirection() const { return AimDirection; }
	FVector GetMuzzleLocation() const;
	const FKadeAnimSet& GetAnimations() const { return Animations; }

	/** For the animation: where the grenade throw clip is (seconds) and how strongly it shows (0..1). */
	void GetThrowPose(float& OutClipTime, float& OutWeight) const;

	// --- Scrap, guns and mods (pickups and the workbench call these) --------
	void AddScrap(int32 Amount);
	bool SpendScrap(int32 Amount); // false (and nothing spent) if Kade can't afford it
	void RefillGrenades();
	void GiveHeavyWeapon(UIronWeaponData* HeavyWeapon);
	void UnlockPrimary(UIronWeaponData* Primary);
	const TArray<TObjectPtr<UIronWeaponData>>& GetUnlockedPrimaries() const { return UnlockedPrimaries; }
	bool OwnsMod(const UIronWeaponMod* Mod) const;
	void AddOwnedMod(UIronWeaponMod* Mod);

	/** Everything a checkpoint or stage exit needs to remember. */
	FIronLoadout MakeLoadout() const;

	// --- World interactions ------------------------------------------------
	/** The bench Kade is standing at (shows the "press Interact" prompt). */
	void SetNearbyWorkbench(AWorkbench* Bench);
	AWorkbench* GetNearbyWorkbench() const;

	/** While set, Kade's input drives the bench menu instead of Kade. */
	void SetActiveWorkbench(AWorkbench* Bench);
	AWorkbench* GetActiveWorkbench() const;

	/** Lock zones: Kade can't leave MinX..MaxX until the wave is cleared. */
	void SetArenaLimits(float MinX, float MaxX);
	void ClearArenaLimits();

	/** Interiors pull the camera closer. 0 = back to CameraDistance. */
	void SetCameraDistanceOverride(float Distance) { CameraDistanceOverride = Distance; }

	// --- Camera ------------------------------------------------------------
	UPROPERTY(EditDefaultsOnly, Category = "Iron March|Camera")
	float CameraDistance = 1800.f;

	/** How far ahead of Kade the camera looks, so you see more of where you're going. */
	UPROPERTY(EditDefaultsOnly, Category = "Iron March|Camera")
	float LookAheadDistance = 300.f;

	UPROPERTY(EditDefaultsOnly, Category = "Iron March|Camera")
	float LookAheadSpeed = 3.f;

	// --- Aim ---------------------------------------------------------------
	/** True = mouse and right stick aim freely in any direction (360 degrees).
	 *  False = they snap to the 8 classic directions. Keyboard-only aim (WASD) is always 8-way. */
	UPROPERTY(EditDefaultsOnly, Category = "Iron March|Aim")
	bool bFreeAim = true;

	// --- Weapons -----------------------------------------------------------
	/** The gun Kade starts a new game with (DA_Rifle). After the first checkpoint the saved loadout is used instead. */
	UPROPERTY(EditDefaultsOnly, Category = "Iron March|Weapons")
	TObjectPtr<UIronWeaponData> StartingPrimary;

	/** How fast the camera moves to a new distance (entering and leaving interiors). */
	UPROPERTY(EditDefaultsOnly, Category = "Iron March|Camera")
	float CameraZoomSpeed = 3.f;

	// --- Grenades ----------------------------------------------------------
	/** Grenades at the start of a new game; workbenches refill up to this many. */
	UPROPERTY(EditDefaultsOnly, Category = "Iron March|Grenades")
	int32 StartingGrenades = 3;

	UPROPERTY(EditDefaultsOnly, Category = "Iron March|Grenades")
	float ThrowSpeed = 1100.f;

	UPROPERTY(EditDefaultsOnly, Category = "Iron March|Grenades")
	float ThrowCooldown = 0.6f;

	/** Seconds from pressing grenade to the grenade leaving his hand (the throw clip is sped up to fit). */
	UPROPERTY(EditDefaultsOnly, Category = "Iron March|Grenades", meta = (ClampMin = "0.05"))
	float ThrowWindup = 0.2f;

	/** Part of the throw clip (Animations.Throw, set in BP_Kade) to play, in clip seconds: start of the
	 *  wind-up, the moment the hand lets go, and the end of the follow-through. Same clip as the Grenadier. */
	UPROPERTY(EditDefaultsOnly, Category = "Iron March|Grenades")
	float ThrowClipStart = 1.3f;

	UPROPERTY(EditDefaultsOnly, Category = "Iron March|Grenades")
	float ThrowClipRelease = 1.85f;

	UPROPERTY(EditDefaultsOnly, Category = "Iron March|Grenades")
	float ThrowClipEnd = 2.8f;

	/** Which grenade class Kade throws (set to BP_IronGrenade in BP_Kade). */
	UPROPERTY(EditDefaultsOnly, Category = "Iron March|Grenades")
	TSubclassOf<AIronGrenade> GrenadeClass;

	// --- Animation --------------------------------------------------------
	/** While running or jumping, Kade's body turns this many degrees toward the camera, so you see his front instead of his back. */
	UPROPERTY(EditDefaultsOnly, Category = "Iron March|Animation", meta = (ClampMin = "-60", ClampMax = "60"))
	float RunTurnTowardCamera = 30.f;

	/** Part of that turn done by the hips (0 = only the waist twists, 1 = the whole body turns from the hips). */
	UPROPERTY(EditDefaultsOnly, Category = "Iron March|Animation", meta = (ClampMin = "0", ClampMax = "1"))
	float RunTurnHipShare = 0.4f;

	/** Clips for UKadeAnimInstance. Default to the UE5 mannequin rifle set in /Game/Characters/Mannequins. */
	UPROPERTY(EditDefaultsOnly, Category = "Iron March|Animation")
	FKadeAnimSet Animations;

	/** When Kade dies, his death clip plays and then physics takes over (ragdoll) for the rest of the fall. */
	UPROPERTY(EditDefaultsOnly, Category = "Iron March|Animation")
	bool bRagdollAfterDeathClip = true;

	/** Start the ragdoll this many seconds before the clip ends, while the body still has some fall in it. */
	UPROPERTY(EditDefaultsOnly, Category = "Iron March|Animation", meta = (ClampMin = "0"))
	float RagdollBeforeClipEnd = 0.15f;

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

	UPROPERTY(EditDefaultsOnly, Category = "Iron March|Input")
	TObjectPtr<UInputAction> InteractAction; // use the workbench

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

	/** Spawns the grenade (at the release moment of the throw animation). */
	void ReleaseGrenade();

	/** Advances the throw animation and releases the grenade on time. */
	void UpdateThrow(float DeltaSeconds);
	void OnReloadPressed();
	void OnAimLockPressed();
	void OnAimLockReleased();
	void OnInteractPressed();

	// --- Gameplay ----------------------------------------------------------
	void UpdateAim();
	void UpdateMovement();
	void UpdateCamera(float DeltaSeconds);
	void UpdateBodyPose();
	void UpdateWorkbenchMenu();
	void ApplyArenaLimits();
	void ApplyLoadout(const FIronLoadout& Loadout);

	UFUNCTION()
	void HandleDeath(AController* Killer);

	/** Runs every frame while dead: switches the body to ragdoll once the death clip has (nearly) finished. */
	void UpdateDeath(float DeltaSeconds);
	void StartRagdoll();

	// --- Components --------------------------------------------------------
	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(VisibleAnywhere, Category = "Health")
	TObjectPtr<UHealthComponent> Health;

	// Kade's body is the inherited ACharacter Mesh (the UE5 mannequin, animated by UKadeAnimInstance).

	/** Sits in Kade's right hand and rotates to point the gun in the aim direction. */
	UPROPERTY(VisibleAnywhere, Category = "Visual")
	TObjectPtr<USceneComponent> AimPivot;

	UPROPERTY(VisibleAnywhere, Category = "Visual")
	TObjectPtr<UStaticMeshComponent> GunMesh;

	/** Visible mod parts on the gun (hidden when no mod is fitted). */
	UPROPERTY(VisibleAnywhere, Category = "Visual")
	TObjectPtr<UStaticMeshComponent> BarrelPartMesh;

	UPROPERTY(VisibleAnywhere, Category = "Visual")
	TObjectPtr<UStaticMeshComponent> MagazinePartMesh;

	UPROPERTY(VisibleAnywhere, Category = "Weapons")
	TObjectPtr<UIronWeaponComponent> Weapon;

	// --- Progress (saved at checkpoints) -------------------------------------
	UPROPERTY()
	TArray<TObjectPtr<UIronWeaponData>> UnlockedPrimaries;

	UPROPERTY()
	TArray<TObjectPtr<UIronWeaponMod>> OwnedMods;

	int32 Scrap = 0;

	// --- State -------------------------------------------------------------
	FVector2D MoveInput = FVector2D::ZeroVector;
	FVector2D AimStickInput = FVector2D::ZeroVector;
	FVector AimDirection = FVector(1.f, 0.f, 0.f);
	float Facing = 1.f;           // +1 = facing right, -1 = facing left
	float CurrentLookAhead = 0.f;

	bool bWantsToFire = false;
	bool bCrouchHeld = false;
	bool bAimLocked = false;
	float GrenadeCooldown = 0.f;

	// Grenade throw animation clock.
	bool bThrowing = false;
	bool bGrenadeReleased = false;
	float ThrowElapsed = 0.f;
	float ThrowRate = 1.f;
	float TimeSinceDeath = 0.f;
	bool bIsRagdoll = false;
	int32 Grenades = 0;

	TWeakObjectPtr<AWorkbench> NearbyWorkbench;
	TWeakObjectPtr<AWorkbench> ActiveWorkbench;
	FIntPoint LastMenuInput = FIntPoint::ZeroValue; // menu moves once per stick flick, not every frame

	bool bArenaLocked = false;
	float ArenaMinX = 0.f;
	float ArenaMaxX = 0.f;
	float CameraDistanceOverride = 0.f;
};
