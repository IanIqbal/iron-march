// Iron March - Grenadier: lobs grenades in arcs to flush Kade out of cover, and fills the wait with a short rifle burst.

#pragma once

#include "CoreMinimal.h"
#include "ConscriptCharacter.h"
#include "GrenadierCharacter.generated.h"

class AIronGrenade;
class UStaticMesh;

/**
 * Same body and brain as a Conscript; only the attacks differ. He alternates two attacks:
 *
 *   1. Grenade: winds up (the glowing grenade in his hand + the throw animation), then lobs it at the
 *      spot where Kade stands when the wind-up ends, so moving away dodges it.
 *   2. Short pause (PauseAfterThrow) so Kade can dodge the grenade without bullets on top.
 *   3. Rifle: his gun flashes red, then a weak, inaccurate burst of RifleBurstCount shots.
 *   4. Normal cooldown, then back to 1.
 *
 * Set RifleBurstCount to 0 for a grenades-only Grenadier. Counter (GDD): keep moving, kill him first.
 */
UCLASS()
class PLATFORMERSHOOTER_API AGrenadierCharacter : public AConscriptCharacter
{
	GENERATED_BODY()

public:
	AGrenadierCharacter();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;

	virtual void FireShot() override;
	virtual void SetTelegraph(bool bOn) override;

	virtual float GetWarnTime() const override;
	virtual int32 GetBurstCount() const override;
	virtual float GetShotInterval() const override;
	virtual float GetCooldownTime() const override;
	virtual void OnAttackFinished() override;

	/** For the animation: where the throw clip is (seconds) and how strongly it shows (0..1). Weight 0 = not throwing. */
	void GetThrowPose(float& OutClipTime, float& OutWeight) const;

	// --- Grenade ---------------------------------------------------------------
	/** Grenade class to throw (BP_IronGrenade). Null = the C++ class. */
	UPROPERTY(EditDefaultsOnly, Category = "Grenadier")
	TSubclassOf<AIronGrenade> GrenadeClass;

	/** Much weaker than Kade's grenades: Kade has one health bar, the enemy has many soldiers. */
	UPROPERTY(EditDefaultsOnly, Category = "Grenadier")
	float GrenadeDamage = 25.f;

	UPROPERTY(EditDefaultsOnly, Category = "Grenadier")
	float GrenadeRadius = 230.f;

	/** Long enough to land, roll a little and give Kade time to run. */
	UPROPERTY(EditDefaultsOnly, Category = "Grenadier")
	float GrenadeFuse = 1.8f;

	/** 0 = flat and fast, 1 = very high and slow. 0.6 gives a readable lob. */
	UPROPERTY(EditDefaultsOnly, Category = "Grenadier", meta = (ClampMin = "0.1", ClampMax = "0.9"))
	float ThrowArc = 0.6f;

	/** Quiet time after a throw before the rifle warning, so the grenade can be dodged on its own. */
	UPROPERTY(EditDefaultsOnly, Category = "Grenadier")
	float PauseAfterThrow = 0.8f;

	// --- Rifle (fills the grenade cooldown) -----------------------------------------
	/** Shots in the rifle burst between grenades. 0 = grenades only. */
	UPROPERTY(EditDefaultsOnly, Category = "Grenadier|Rifle", meta = (ClampMin = "0"))
	int32 RifleBurstCount = 2;

	/** How long the gun glows red before the burst. */
	UPROPERTY(EditDefaultsOnly, Category = "Grenadier|Rifle")
	float RifleWarnTime = 0.4f;

	/** Slower than a Conscript's burst (0.15). */
	UPROPERTY(EditDefaultsOnly, Category = "Grenadier|Rifle")
	float RifleShotInterval = 0.25f;

	/** Random spread either side of the aim, in degrees. Conscripts have none. */
	UPROPERTY(EditDefaultsOnly, Category = "Grenadier|Rifle")
	float RifleSpreadDegrees = 6.f;

	// His rifle mesh is the Conscript's GunModel (Conscript|Look).

	// --- Throw animation (MM_Grenade_Toss) ------------------------------------------
	// The clip is 3.2 s and starts slowly, so only part of it is used, sped up so the
	// release frame lands exactly when the grenade spawns (the end of the wind-up).

	/** Clip time (s) where the wind-up starts. */
	UPROPERTY(EditDefaultsOnly, Category = "Grenadier|Animation")
	float ThrowClipStart = 1.0f;

	/** Clip time (s) where the hand lets go. */
	UPROPERTY(EditDefaultsOnly, Category = "Grenadier|Animation")
	float ThrowClipRelease = 1.85f;

	/** Clip time (s) where the follow-through is done and the hands are back on the rifle. */
	UPROPERTY(EditDefaultsOnly, Category = "Grenadier|Animation")
	float ThrowClipEnd = 2.8f;

	/** Where the held grenade sits, in right-hand bone space (cm). The fingers run along -X. */
	UPROPERTY(EditDefaultsOnly, Category = "Grenadier|Animation")
	FVector HeldGrenadeOffset = FVector(-10.f, 0.f, -3.f);

	/** Held grenade size (scale of a 100 cm sphere). */
	UPROPERTY(EditDefaultsOnly, Category = "Grenadier|Animation")
	float HeldGrenadeSize = 0.2f;

private:
	bool IsGrenadeTurn() const { return bGrenadeTurn || RifleBurstCount <= 0; }

	/** The grenade held in his right hand during the wind-up. */
	UPROPERTY(VisibleAnywhere, Category = "Visual")
	TObjectPtr<UStaticMeshComponent> HeldGrenade;

	/** True = the next attack is a grenade, false = the rifle burst. */
	bool bGrenadeTurn = true;

	/** What the attack that just ended was (picks the cooldown length). */
	bool bLastAttackWasGrenade = false;

	// Throw animation clock.
	bool bThrowPlaying = false;
	float ThrowElapsed = 0.f;
	float ThrowRate = 1.f;
};
