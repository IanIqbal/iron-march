// Iron March - Conscript: the basic Directorate rifleman.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "KadeAnimInstance.h"
#include "ConscriptCharacter.generated.h"

class UStaticMeshComponent;
class UHealthComponent;
class AIronProjectile;
class AScrapPickup;
class UAnimSequence;
class UStaticMesh;
class UNiagaraSystem;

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

	// Attack timing read by the AI. The defaults return the "Conscript|AI" numbers below;
	// the Grenadier overrides them because it alternates between two attacks.
	virtual float GetWarnTime() const { return WarnTime; }
	virtual int32 GetBurstCount() const { return BurstCount; }
	virtual float GetShotInterval() const { return ShotInterval; }
	virtual float GetCooldownTime() const { return FMath::FRandRange(CooldownMin, CooldownMax); }

	/** The AI calls this after the last shot of an attack, just before the cooldown starts. */
	virtual void OnAttackFinished() {}

	FVector GetMuzzleLocation() const;
	bool IsDead() const;
	UHealthComponent* GetHealth() const { return Health; }
	const FKadeAnimSet& GetAnimations() const { return Animations; }

	/** Speed of the death clip (randomised a little per soldier so a group doesn't fall in sync). */
	float GetDeathPlayRate() const { return DeathPlayRate; }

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

	/** If true, enemies bump into each other so they never stand inside one another. Kade always walks through enemies. */
	UPROPERTY(EditDefaultsOnly, Category = "Conscript")
	bool bBlocksOtherEnemies = true;

	/** Distance from the shoulder to the gun's muzzle, where bullets appear. */
	UPROPERTY(EditDefaultsOnly, Category = "Conscript")
	float MuzzleLength = 75.f;

	/** Which bullet class this Conscript fires (set to BP_IronProjectile in BP_Conscript). */
	UPROPERTY(EditDefaultsOnly, Category = "Conscript")
	TSubclassOf<AIronProjectile> ProjectileClass;

	/** Niagara muzzle flash for each rifle shot. Null = no flash. */
	UPROPERTY(EditDefaultsOnly, Category = "Conscript")
	TObjectPtr<UNiagaraSystem> MuzzleFlash;

	UPROPERTY(EditDefaultsOnly, Category = "Conscript", meta = (EditCondition = "MuzzleFlash != nullptr"))
	float MuzzleFlashScale = 1.f;

	// --- Loot ----------------------------------------------------------------
	/** Scrap dropped on death (the workbench currency). Null class = no drop. */
	UPROPERTY(EditDefaultsOnly, Category = "Conscript|Loot")
	TSubclassOf<AScrapPickup> ScrapClass;

	UPROPERTY(EditDefaultsOnly, Category = "Conscript|Loot")
	int32 ScrapValue = 10;

	// --- Look ----------------------------------------------------------------
	// Enemies use the same mannequin as Kade, so they are told apart by colour and headgear:
	// Kade is the plain white mannequin with no helmet; soldiers wear tinted uniforms and a coloured helmet.

	/** Torso colour (the mannequin's "Paint Tint"). Arms, legs and head get a darker shade of it. */
	UPROPERTY(EditDefaultsOnly, Category = "Conscript|Look")
	FLinearColor UniformColor = FLinearColor(0.28f, 0.32f, 0.12f);

	/** Helmet colour, also used for the chest logo. Red = Conscript, orange = Grenadier, black = Sniper. */
	UPROPERTY(EditDefaultsOnly, Category = "Conscript|Look")
	FLinearColor BeretColor = FLinearColor(0.55f, 0.06f, 0.04f);

	/** While running or jumping, the body turns this many degrees toward the camera, so you see his front instead of his back. */
	UPROPERTY(EditDefaultsOnly, Category = "Conscript|Look", meta = (ClampMin = "-60", ClampMax = "60"))
	float RunTurnTowardCamera = 30.f;

	/** Part of that turn done by the hips (0 = only the waist twists, 1 = the whole body turns from the hips). */
	UPROPERTY(EditDefaultsOnly, Category = "Conscript|Look", meta = (ClampMin = "0", ClampMax = "1"))
	float RunTurnHipShare = 0.4f;

	/** Animation clips (default: the mannequin rifle set, like Kade). */
	UPROPERTY(EditDefaultsOnly, Category = "Conscript|Look")
	FKadeAnimSet Animations;

	/** Greybox gun: scale of a 100 cm cube (X = length). Only used when GunModel is empty. */
	UPROPERTY(EditDefaultsOnly, Category = "Conscript|Look")
	FVector GunScale = FVector(0.7f, 0.1f, 0.12f);

	/** Real gun mesh (default: the UE template SM_Rifle, same as Kade's). Empty = the greybox gun above. */
	UPROPERTY(EditDefaultsOnly, Category = "Conscript|Look")
	TObjectPtr<UStaticMesh> GunModel;

	/** Places GunModel relative to the hand (the aim pivot). +X = aim direction. The template rifle points along +Y, so Yaw -90. */
	UPROPERTY(EditDefaultsOnly, Category = "Conscript|Look")
	FTransform GunModelTransform = FTransform(FRotator(0.f, -90.f, 0.f));

	/** Grip-to-muzzle length of GunModel in cm (where bullets appear). */
	UPROPERTY(EditDefaultsOnly, Category = "Conscript|Look")
	float GunModelLength = 52.f;

	// --- Death -------------------------------------------------------------------
	// Bullet kills play a death clip picked at random from the pool that matches where the shot came from.
	// Explosion kills switch the body to a ragdoll and throw it away from the blast.

	/** Shot from the front: clips that fall backwards or sideways. */
	UPROPERTY(EditDefaultsOnly, Category = "Conscript|Death")
	TArray<TObjectPtr<UAnimSequence>> DeathsShotFromFront;

	/** Shot from behind: clips that fall forwards or sideways. */
	UPROPERTY(EditDefaultsOnly, Category = "Conscript|Death")
	TArray<TObjectPtr<UAnimSequence>> DeathsShotFromBehind;

	/** Each death clip plays at 1 +/- this speed (0.12 = 88% to 112%). */
	UPROPERTY(EditDefaultsOnly, Category = "Conscript|Death", meta = (ClampMin = "0", ClampMax = "0.5"))
	float DeathPlayRateVariation = 0.12f;

	/** The mannequin death clips stop mid-fall (they're made to hand over to physics), so finish the fall as a ragdoll. */
	UPROPERTY(EditDefaultsOnly, Category = "Conscript|Death")
	bool bRagdollAfterDeathClip = true;

	/** Explosion kills become a ragdoll instead of playing a clip. */
	UPROPERTY(EditDefaultsOnly, Category = "Conscript|Death")
	bool bRagdollOnExplosion = true;

	/** How fast an explosion throws the body sideways, away from the blast (cm/s). */
	UPROPERTY(EditDefaultsOnly, Category = "Conscript|Death")
	float RagdollLaunchSpeed = 700.f;

	/** Upward part of the throw (cm/s). */
	UPROPERTY(EditDefaultsOnly, Category = "Conscript|Death")
	float RagdollLaunchUp = 450.f;

	/** Seconds the body stays after death (including sinking away). 0 = bodies stay for the rest of the stage. */
	UPROPERTY(EditDefaultsOnly, Category = "Conscript|Death", meta = (ClampMin = "0"))
	float CorpseTime = 0.f;

	/** Ragdolls stop simulating physics this long after they start, once they've settled (saves performance). */
	UPROPERTY(EditDefaultsOnly, Category = "Conscript|Death", meta = (ClampMin = "0.5"))
	float RagdollSettleTime = 3.f;

	/** The last seconds of CorpseTime, during which the body sinks through the floor (unused when CorpseTime is 0). */
	UPROPERTY(EditDefaultsOnly, Category = "Conscript|Death", meta = (ClampMin = "0.1"))
	float CorpseSinkTime = 0.6f;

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

	/** Placed guards: stand still (doing nothing) until Kade is this close along X, then fight.
	 *  0 = always awake (wave enemies). Set it on enemies placed in the level so they don't march off at level start. */
	UPROPERTY(EditAnywhere, Category = "Conscript|AI", meta = (ClampMin = "0"))
	float WaitForPlayerDistance = 0.f;

	/** Never walks; stays where it was placed (Snipers on rooftops). */
	UPROPERTY(EditAnywhere, Category = "Conscript|AI")
	bool bHoldsPosition = false;

	/** Snap the aim to the nearest of 8 directions (older, easier to read).
	 *  Off by default: enemies aim at any angle (360 degrees), straight at Kade, like his mouse/stick aim.
	 *  The aim still locks during the red warning, so shots stay dodgeable. */
	UPROPERTY(EditDefaultsOnly, Category = "Conscript|AI")
	bool bSnapAimToEightWay = false;

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	virtual void HandleDeath(AController* Killer);

	/** Gives the mannequin its uniform colours (a per-soldier copy of each material). */
	void ApplyUniform();

	void DropScrap();

	/** Turns the body into a ragdoll, starting from its current pose, moving at LaunchVelocity. */
	void StartRagdoll(const FVector& LaunchVelocity);

	/** Red warning on the gun (true) or its normal look (false). */
	void SetGunWarning(bool bOn);
	bool bGunWarning = false;

	/** Moves the body down through the floor near the end of CorpseTime. */
	void UpdateCorpse(float DeltaSeconds);

	float DeathPlayRate = 1.f;
	float TimeSinceDeath = 0.f;
	float RagdollStartTime = 0.f;
	bool bIsRagdoll = false;
	bool bSinking = false;

	/** Seconds the warning has been showing (0 when off). */
	float TelegraphTime = 0.f;
	bool bTelegraphOn = false;

	UPROPERTY(VisibleAnywhere, Category = "Conscript")
	TObjectPtr<UHealthComponent> Health;

	/** Helmet on the mannequin's head bone. */
	UPROPERTY(VisibleAnywhere, Category = "Visual")
	TObjectPtr<UStaticMeshComponent> HelmetMesh;

	UPROPERTY(VisibleAnywhere, Category = "Visual")
	TObjectPtr<USceneComponent> AimPivot;

	UPROPERTY(VisibleAnywhere, Category = "Visual")
	TObjectPtr<UStaticMeshComponent> GunMesh;

private:
	FVector AimDirection = FVector(-1.f, 0.f, 0.f);
};
