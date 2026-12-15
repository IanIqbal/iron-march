// Iron March - run state that survives level loads.

#include "IronMarchGameInstance.h"

#include "IronStoryData.h"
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

bool UIronMarchGameInstance::IsBehindCheckpoint(const AActor* Actor)
{
	const UIronMarchGameInstance* GameInstance = Actor ? Cast<UIronMarchGameInstance>(Actor->GetGameInstance()) : nullptr;
	return GameInstance && Actor->GetActorLocation().X < GameInstance->GetCheckpointX(Actor);
}

// =============================================================================
// Game flow
// =============================================================================

void UIronMarchGameInstance::StartNewGame()
{
	Loadout = FIronLoadout();       // bValid = false: Kade starts with his class defaults
	CheckpointLevel.Reset();
	CurrentStage.Reset();
	QueueStory(OpeningStory, FirstStage);
}

void UIronMarchGameInstance::QueueStory(UIronStoryData* Story, const TSoftObjectPtr<UWorld>& NextLevel)
{
	PendingStory = Story;
	LevelAfterStory = NextLevel;
}

void UIronMarchGameInstance::FinishStory(const UObject* WorldContext)
{
	PendingStory = nullptr;
	if (LevelAfterStory.IsNull())
	{
		// The ending: the run is over, back to a fresh main menu.
		Loadout = FIronLoadout();
		CheckpointLevel.Reset();
		CurrentStage.Reset();
		OpenFrontend(WorldContext);
		return;
	}
	UGameplayStatics::OpenLevelBySoftObjectPtr(WorldContext, LevelAfterStory);
}

void UIronMarchGameInstance::OpenFrontend(const UObject* WorldContext)
{
	UGameplayStatics::OpenLevelBySoftObjectPtr(WorldContext, FrontendLevel);
}

void UIronMarchGameInstance::ContinueRun(const UObject* WorldContext)
{
	if (HasRunInProgress())
	{
		UGameplayStatics::OpenLevel(WorldContext, FName(*CurrentStage));
	}
}
