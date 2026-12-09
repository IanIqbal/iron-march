// Iron March - the run's memory: survives level loads, so checkpoints and stage changes keep your progress.

#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "IronMarchGameInstance.generated.h"

class UIronWeaponData;
class UIronWeaponMod;

/** Which mods are bolted onto one primary weapon. */
USTRUCT()
struct FIronFittedMods
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<UIronWeaponMod> Barrel;

	UPROPERTY()
	TObjectPtr<UIronWeaponMod> Magazine;
};

/** Everything Kade carries from one checkpoint (or stage) to the next. */
USTRUCT()
struct FIronLoadout
{
	GENERATED_BODY()

	/** False until the first checkpoint: Kade then uses his class defaults. */
	UPROPERTY()
	bool bValid = false;

	UPROPERTY()
	int32 Scrap = 0;

	UPROPERTY()
	int32 Grenades = 0;

	UPROPERTY()
	TObjectPtr<UIronWeaponData> EquippedPrimary;

	UPROPERTY()
	TArray<TObjectPtr<UIronWeaponData>> UnlockedPrimaries;

	/** Mods already paid for. Owned mods can be swapped at any bench for free. */
	UPROPERTY()
	TArray<TObjectPtr<UIronWeaponMod>> OwnedMods;

	/** What is fitted to each primary, so swapping guns keeps each gun's setup. */
	UPROPERTY()
	TMap<TObjectPtr<UIronWeaponData>, FIronFittedMods> FittedMods;
};

/**
 * Unreal keeps one GameInstance alive for the whole session, while levels (and everything in them)
 * are thrown away on every reload. So this is where the "save" for checkpoints lives.
 * Heavy weapons and health are deliberately NOT saved: you respawn with full health and your primary.
 */
UCLASS()
class PLATFORMERSHOOTER_API UIronMarchGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	/** Remembers a checkpoint in the current level. Respawns happen here until a later one is reached. */
	void SaveCheckpoint(const UObject* WorldContext, const FTransform& RespawnTransform, const FIronLoadout& Loadout);

	/** Saves the loadout for the start of the next stage (no respawn point yet: that level's PlayerStart is used). */
	void SaveForNextStage(const FIronLoadout& Loadout);

	/** Where to respawn in this level, if a checkpoint here was reached. */
	bool GetRespawnTransform(const UObject* WorldContext, FTransform& OutTransform) const;

	/** How far right (X) the saved checkpoint in this level is. -infinity if none. */
	float GetCheckpointX(const UObject* WorldContext) const;

	const FIronLoadout& GetLoadout() const { return Loadout; }

private:
	UPROPERTY()
	FIronLoadout Loadout;

	/** Level name of the saved checkpoint (e.g. "L_Stage1_Greybox"). Empty = none. */
	FString CheckpointLevel;

	FTransform CheckpointTransform;
};
