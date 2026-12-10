// Iron March - stage exit.

#include "StageExit.h"

#include "Components/BoxComponent.h"
#include "IronMarchGameInstance.h"
#include "IronMarchHUD.h"
#include "KadeCharacter.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

AStageExit::AStageExit()
{
	PrimaryActorTick.bCanEverTick = false;

	Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger"));
	Trigger->InitBoxExtent(FVector(100.f, 300.f, 600.f));
	Trigger->SetCollisionProfileName(TEXT("Trigger"));
	Trigger->ShapeColor = FColor::Magenta;
	RootComponent = Trigger;
}

void AStageExit::BeginPlay()
{
	Super::BeginPlay();
	Trigger->OnComponentBeginOverlap.AddDynamic(this, &AStageExit::HandleOverlap);
}

void AStageExit::HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	AKadeCharacter* Kade = Cast<AKadeCharacter>(OtherActor);
	if (bTriggered || !Kade || Kade->IsDead())
	{
		return;
	}
	bTriggered = true;

	if (NextLevel.IsNull() && !StoryAfter)
	{
		AIronMarchHUD::ShowToast(this, ClearMessage + TEXT("  -  TO BE CONTINUED"), 6.f);
		return;
	}

	// Save now (not after the delay) so nothing that happens in the last seconds changes the loadout.
	if (UIronMarchGameInstance* GameInstance = GetGameInstance<UIronMarchGameInstance>())
	{
		GameInstance->SaveForNextStage(Kade->MakeLoadout());
		GameInstance->QueueStory(StoryAfter, NextLevel);
	}
	AIronMarchHUD::ShowToast(this, ClearMessage, Delay);
	GetWorldTimerManager().SetTimer(LoadTimer, this, &AStageExit::LoadNextLevel, Delay, false);
}

void AStageExit::LoadNextLevel()
{
	UIronMarchGameInstance* GameInstance = GetGameInstance<UIronMarchGameInstance>();
	if (StoryAfter && GameInstance)
	{
		GameInstance->OpenFrontend(this); // the frontend shows the queued panels, then loads NextLevel
	}
	else
	{
		UGameplayStatics::OpenLevelBySoftObjectPtr(this, NextLevel);
	}
}
