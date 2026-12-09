// Iron March - Grenadier: lobs grenades in arcs to flush Kade out of cover.

#pragma once

#include "CoreMinimal.h"
#include "ConscriptCharacter.h"
#include "GrenadierCharacter.generated.h"

class AIronGrenade;

/**
 * Same body and brain as a Conscript; only the attack differs.
 * Instead of a bullet burst, FireShot() throws one grenade at the spot where Kade stands
 * when the warning ends, so moving away dodges it. Counter (GDD): keep moving, kill him first.
 */
UCLASS()
class PLATFORMERSHOOTER_API AGrenadierCharacter : public AConscriptCharacter
{
	GENERATED_BODY()

public:
	AGrenadierCharacter();

	virtual void FireShot() override;
	virtual void SetTelegraph(bool bOn) override;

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

private:
	/** The grenade held up in his hand while he winds up the throw. */
	UPROPERTY(VisibleAnywhere, Category = "Visual")
	TObjectPtr<UStaticMeshComponent> HeldGrenade;
};
