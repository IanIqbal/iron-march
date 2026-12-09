// Iron March - enemy wave trigger.

#include "EnemySpawnTrigger.h"

#include "Components/BoxComponent.h"
#include "ConscriptCharacter.h"
#include "Engine/World.h"
#include "HealthComponent.h"
#include "IronMarchHUD.h"
#include "KadeCharacter.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

AEnemySpawnTrigger::AEnemySpawnTrigger()
{
	PrimaryActorTick.bCanEverTick = false;

	// A tall, thin box across the play plane: crossing it starts the wave.
	Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger"));
	Trigger->InitBoxExtent(FVector(50.f, 300.f, 600.f));
	Trigger->SetCollisionProfileName(TEXT("Trigger"));
	Trigger->ShapeColor = FColor::Orange;
	RootComponent = Trigger;

	// Default: two points about one screen ahead.
	SpawnPoints.Add(FVector(1500.f, 0.f, 0.f));
	SpawnPoints.Add(FVector(1800.f, 0.f, 0.f));
}

void AEnemySpawnTrigger::BeginPlay()
{
	Super::BeginPlay();
	Trigger->OnComponentBeginOverlap.AddDynamic(this, &AEnemySpawnTrigger::HandleOverlap);
}

void AEnemySpawnTrigger::HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (bTriggered || UHealthComponent::GetTeamOf(OtherActor) != EIronTeam::Player)
	{
		return;
	}
	bTriggered = true;

	if (bLockArena)
	{
		if (AKadeCharacter* Kade = Cast<AKadeCharacter>(OtherActor))
		{
			const float X = GetActorLocation().X;
			Kade->SetArenaLimits(X + LockLeft, X + LockRight);
			bLocked = true;
			AIronMarchHUD::ShowToast(this, TEXT("CLEAR THE AREA"));
		}
	}
	SpawnNext();
}

void AEnemySpawnTrigger::SpawnNext()
{
	if (SpawnPoints.Num() == 0 || SpawnedCount >= EnemyCount)
	{
		return;
	}

	const FVector Location = GetActorTransform().TransformPosition(SpawnPoints[SpawnedCount % SpawnPoints.Num()]);
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	// Which enemy type: follow the sequence if there is one.
	TSubclassOf<AConscriptCharacter> EnemyClass = ConscriptClass;
	if (EnemySequence.Num() > 0 && EnemySequence[SpawnedCount % EnemySequence.Num()])
	{
		EnemyClass = EnemySequence[SpawnedCount % EnemySequence.Num()];
	}
	if (!EnemyClass)
	{
		EnemyClass = AConscriptCharacter::StaticClass();
	}

	// Enemies face left (toward where Kade comes from); the AI turns them as needed.
	if (AConscriptCharacter* Enemy = GetWorld()->SpawnActor<AConscriptCharacter>(EnemyClass, Location, FRotator(0.f, 180.f, 0.f), Params))
	{
		Enemy->bFiresLow = Enemy->bCanFireLow && FMath::FRand() < LowShooterChance;
		Enemy->GetHealth()->OnDeath.AddDynamic(this, &AEnemySpawnTrigger::HandleEnemyDeath);
		++AliveCount;
	}

	++SpawnedCount;
	if (SpawnedCount < EnemyCount)
	{
		GetWorldTimerManager().SetTimer(SpawnTimer, this, &AEnemySpawnTrigger::SpawnNext, SpawnInterval, false);
	}
}

void AEnemySpawnTrigger::HandleEnemyDeath(AController* Killer)
{
	--AliveCount;
	TryUnlock();
}

void AEnemySpawnTrigger::TryUnlock()
{
	// Done when the whole wave has arrived and nobody is left standing.
	if (!bLocked || SpawnedCount < EnemyCount || AliveCount > 0)
	{
		return;
	}
	bLocked = false;
	if (AKadeCharacter* Kade = Cast<AKadeCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
	{
		Kade->ClearArenaLimits();
	}
	AIronMarchHUD::ShowToast(this, TEXT("AREA CLEAR  -  MOVE ON"));
}
