// Iron March - the final boss: Colonel Wren's tank on the docks.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "TankBoss.generated.h"

class UBoxComponent;
class UStaticMeshComponent;
class UHealthComponent;
class ATankWeakPoint;
class AIronProjectile;
class AIronExplosion;
class AConscriptCharacter;
class UNiagaraSystem;

/**
 * GDD: "2 phases (cannon shells, then machine-gun sweeps plus Conscript reinforcements).
 * Its weak points are the treads, then the hatch."
 *
 *   Dormant  -> waits until Kade gets close, then locks the arena.
 *   Treads   -> the cannon fires big shells (red barrel = warning; the aim locks just before the shot).
 *               Only the front tread can be hurt: it sits low, so crouch and shoot it.
 *               Standing on the hull is not safe: the tank lurches and throws Kade off.
 *   Hatch    -> the hatch opens and Wren pops up. The bow machine gun sweeps LOW (jump it) or HIGH
 *               (crouch under it), Conscripts run in, Wren shoots his pistol. Climb on the hull and
 *               shoot the hatch.
 *   Destroyed-> explosions, the wreck sinks into the dock, the arena opens.
 *
 * Built facing left (toward Kade). Place it with its tracks on the floor.
 * It is a Pawn only so it can own a controller: that lets the friendly-fire rules know its shells are enemy fire.
 */
UCLASS()
class PLATFORMERSHOOTER_API ATankBoss : public APawn
{
	GENERATED_BODY()

public:
	ATankBoss();

	virtual void Tick(float DeltaSeconds) override;

	/** For the HUD: the boss currently fighting Kade in this world, if any. */
	static ATankBoss* FindActiveBoss(const UWorld* World);
	bool IsFighting() const { return Phase == EPhase::Treads || Phase == EPhase::Hatch; }

	/** Health of the current weak point, 0-1. Phase 1 is the first half of the bar, phase 2 the second. */
	float GetBossHealthPercent() const;

	UPROPERTY(EditAnywhere, Category = "Boss")
	FString BossName = TEXT("COLONEL WREN");

	// --- Arena ---------------------------------------------------------------
	/** The fight starts when Kade comes this close (cm, horizontally). */
	UPROPERTY(EditAnywhere, Category = "Boss|Arena")
	float ActivationDistance = 1500.f;

	/** Left edge of the arena, relative to the tank. The right edge is the tank itself. */
	UPROPERTY(EditAnywhere, Category = "Boss|Arena")
	float ArenaLeft = -2100.f;

	/** Camera distance during the fight (normal is 1800), so the whole tank and arena fit on screen. */
	UPROPERTY(EditAnywhere, Category = "Boss|Arena")
	float ArenaCameraDistance = 2600.f;

	// --- Phase 1: cannon -------------------------------------------------------
	UPROPERTY(EditAnywhere, Category = "Boss|Cannon")
	float TreadsHealth = 700.f;

	UPROPERTY(EditAnywhere, Category = "Boss|Cannon")
	float CannonWarnTime = 1.1f;

	/** The barrel stops following Kade this long before it fires. Moving after that dodges the shell. */
	UPROPERTY(EditAnywhere, Category = "Boss|Cannon")
	float CannonLockTime = 0.4f;

	UPROPERTY(EditAnywhere, Category = "Boss|Cannon")
	float CannonCooldown = 1.4f;

	UPROPERTY(EditAnywhere, Category = "Boss|Cannon")
	float ShellSpeed = 1500.f;

	UPROPERTY(EditAnywhere, Category = "Boss|Cannon")
	float ShellDamage = 30.f;

	UPROPERTY(EditAnywhere, Category = "Boss|Cannon")
	float ShellRadius = 200.f;

	// --- Phase 2: machine gun, Wren, reinforcements --------------------------
	UPROPERTY(EditAnywhere, Category = "Boss|Hatch")
	float HatchHealth = 450.f;

	UPROPERTY(EditAnywhere, Category = "Boss|Hatch")
	float SweepWarnTime = 0.9f;

	UPROPERTY(EditAnywhere, Category = "Boss|Hatch")
	float SweepDuration = 1.6f;

	UPROPERTY(EditAnywhere, Category = "Boss|Hatch")
	float SweepShotInterval = 0.07f;

	UPROPERTY(EditAnywhere, Category = "Boss|Hatch")
	float SweepBulletDamage = 7.f;

	/** Wren's pistol: one shot this often while Kade is within range. */
	UPROPERTY(EditAnywhere, Category = "Boss|Hatch")
	float PistolInterval = 1.3f;

	UPROPERTY(EditAnywhere, Category = "Boss|Hatch")
	float PistolRange = 900.f;

	UPROPERTY(EditAnywhere, Category = "Boss|Hatch")
	TSubclassOf<AConscriptCharacter> ReinforcementClass;

	UPROPERTY(EditAnywhere, Category = "Boss|Hatch")
	float ReinforcementInterval = 9.f;

	UPROPERTY(EditAnywhere, Category = "Boss|Hatch")
	int32 MaxReinforcements = 3;

	/** Where reinforcements appear, relative to the tank. Drag them in the viewport. */
	UPROPERTY(EditAnywhere, Category = "Boss|Hatch", meta = (MakeEditWidget = true))
	TArray<FVector> ReinforcementPoints;

	// --- Classes -----------------------------------------------------------------
	UPROPERTY(EditDefaultsOnly, Category = "Boss|Classes")
	TSubclassOf<AIronProjectile> ProjectileClass;

	UPROPERTY(EditDefaultsOnly, Category = "Boss|Classes")
	TSubclassOf<AIronExplosion> ExplosionClass;

	/** Niagara blast at the cannon mouth. Null = the greybox flash ball. */
	UPROPERTY(EditDefaultsOnly, Category = "Boss|Effects")
	TObjectPtr<UNiagaraSystem> CannonMuzzleFlash;

	UPROPERTY(EditDefaultsOnly, Category = "Boss|Effects")
	float CannonMuzzleFlashScale = 2.5f;

	/** Niagara flash for the machine gun and Wren's pistol. Null = no flash. */
	UPROPERTY(EditDefaultsOnly, Category = "Boss|Effects")
	TObjectPtr<UNiagaraSystem> GunMuzzleFlash;

protected:
	virtual void BeginPlay() override;

private:
	enum class EPhase : uint8 { Dormant, Treads, Hatch, Destroyed };
	enum class EAttack : uint8 { Rest, CannonWarn, SweepWarn, Sweep };

	void StartFight();
	void TickTreadsPhase(float DeltaSeconds);
	void TickHatchPhase(float DeltaSeconds);
	void TickDestroyed(float DeltaSeconds);

	void AimCannonAt(const FVector& Target);
	void FireCannon();
	void FireSweepBullet();
	void FireWrenPistol();
	void SpawnReinforcement();
	bool IsKadeOnHull() const;
	void SetGlow(UStaticMeshComponent* Part, bool bWarning);

	UFUNCTION()
	void HandleTreadsDestroyed(AController* Killer);

	UFUNCTION()
	void HandleHatchDestroyed(AController* Killer);

	UFUNCTION()
	void HandleReinforcementDeath(AController* Killer);

	// --- Greybox tank (all built facing -X) ---
	UPROPERTY(VisibleAnywhere, Category = "Visual")
	TObjectPtr<USceneComponent> Base;

	/** Solid like a wall: blocks Kade and bullets. Kade can stand on it. */
	UPROPERTY(VisibleAnywhere, Category = "Visual")
	TObjectPtr<UStaticMeshComponent> Hull;

	UPROPERTY(VisibleAnywhere, Category = "Visual")
	TObjectPtr<UStaticMeshComponent> Tracks;

	UPROPERTY(VisibleAnywhere, Category = "Visual")
	TObjectPtr<UStaticMeshComponent> Turret;

	UPROPERTY(VisibleAnywhere, Category = "Visual")
	TObjectPtr<USceneComponent> CannonPivot;

	UPROPERTY(VisibleAnywhere, Category = "Visual")
	TObjectPtr<UStaticMeshComponent> CannonBarrel;

	UPROPERTY(VisibleAnywhere, Category = "Visual")
	TObjectPtr<UStaticMeshComponent> HatchLid;

	UPROPERTY(VisibleAnywhere, Category = "Visual")
	TObjectPtr<UStaticMeshComponent> WrenHead;

	UPROPERTY(VisibleAnywhere, Category = "Visual")
	TObjectPtr<UStaticMeshComponent> WrenCap;

	/** Bow machine gun on the front of the hull; slides up or down to show which sweep is coming. */
	UPROPERTY(VisibleAnywhere, Category = "Visual")
	TObjectPtr<UStaticMeshComponent> MachineGun;

	/** Gives the tank a team (Enemy), so Conscripts' bullets pass through it. It is never damaged itself. */
	UPROPERTY(VisibleAnywhere, Category = "Boss")
	TObjectPtr<UHealthComponent> Health;

	UPROPERTY()
	TObjectPtr<ATankWeakPoint> TreadsPoint;

	UPROPERTY()
	TObjectPtr<ATankWeakPoint> HatchPoint;

	// --- State ---
	EPhase Phase = EPhase::Dormant;
	EAttack Attack = EAttack::Rest;
	float AttackTimer = 0.f;
	float SweepShotTimer = 0.f;
	bool bSweepHigh = false;
	int32 AttacksSinceSweep = 0;
	FVector CannonAim = FVector(-1.f, 0.f, 0.f);
	float OnHullTime = 0.f;
	float PistolTimer = 0.f;
	float ReinforcementTimer = 0.f;
	int32 AliveReinforcements = 0;
	int32 NextReinforcementPoint = 0;
	float DestroyedTime = 0.f;
	float NextWreckBlast = 0.f;
	FVector StartLocation = FVector::ZeroVector;
};
