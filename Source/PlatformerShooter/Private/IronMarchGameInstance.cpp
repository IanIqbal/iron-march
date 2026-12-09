// Iron March - run state that survives level loads.

#include "IronMarchGameInstance.h"

#include "Kismet/GameplayStatics.h"

void UIronMarchGameInstance::SaveCheckpoint(const UObject* WorldContext, const FTransform& RespawnTransform, const FIronLoadout& InLoadout)
{
	Loadout = InLoadout;
	Loadout.bValid = true;
	CheckpointLevel = UGameplayStatics::GetCurrentLevelName(WorldContext, true);
	CheckpointTransform = RespawnTransform;
}

void UIronMarchGameInstance::SaveForNextStage(const FIronLoadout& InLoadout)
{
	Loadout = InLoadout;
	Loadout.bValid = true;
	CheckpointLevel.Reset(); // the next level starts at its PlayerStart
}

bool UIronMarchGameInstance::GetRespawnTransform(const UObject* WorldContext, FTransform& OutTransform) const
{
	if (CheckpointLevel.IsEmpty() || CheckpointLevel != UGameplayStatics::GetCurrentLevelName(WorldContext, true))
	{
		return false;
	}
	OutTransform = CheckpointTransform;
	return true;
}

float UIronMarchGameInstance::GetCheckpointX(const UObject* WorldContext) const
{
	FTransform Transform;
	return GetRespawnTransform(WorldContext, Transform) ? Transform.GetLocation().X : -UE_BIG_NUMBER;
}
