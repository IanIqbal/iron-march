// Iron March - enemy wave trigger.

#include "EnemySpawnTrigger.h"

#include "Components/BoxComponent.h"
#include "ConscriptCharacter.h"
#include "EnemyBarracks.h"
#include "Engine/World.h"
#include "HealthComponent.h"
#include "IronMarchGameInstance.h"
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

	// Respawned at a checkpoint past this wave: it was already fought, so it stays done.
	// (Its barracks may still be near enough to call StartWave, but that is now a no-op.)
	if (UIronMarchGameInstance::IsBehindCheckpoint(this))
	{
		bWaveStarted = true;
		bLockEngaged = true;
		SpawnedCount = EnemyCount;
		return;
	}

	Trigger->OnComponentBeginOverlap.AddDynamic(this, &AEnemySpawnTrigger::HandleOverlap);

	// Barracks waves start when Kade comes near the barracks.
	for (AEnemyBarracks* Barracks : SpawnFrom)
	{
		if (Barracks)
		{
			Barracks->RegisterWave(this);
		}
	}

	// Placed guards count toward the lock zone, like the wave's own enemies.
	for (AConscriptCharacter* Guard : PlacedEnemies)
	{
		// Guards behind the checkpoint remove themselves (see AConscriptCharacter::BeginPlay): don't wait for them.
		if (IsValid(Guard) && !Guard->IsDead() && !UIronMarchGameInstance::IsBehindCheckpoint(Guard))
		{
			Guard->GetHealth()->OnDeath.AddDynamic(this, &AEnemySpawnTrigger::HandleEnemyDeath);
			++AliveCount;
		}
	}
}

void AEnemySpawnTrigger::HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (bLockEngaged || UHealthComponent::GetTeamOf(OtherActor) != EIronTeam::Player)
	{
		return;
	}

	if (bLockArena)
	{
		if (AKadeCharacter* Kade = Cast<AKadeCharacter>(OtherActor))
		{
			bLockEngaged = true;
			const float X = GetActorLocation().X;
			Kade->SetArenaLimits(X + LockLeft, X + LockRight);
			bLocked = true;
			AIronMarchHUD::ShowToast(this, TEXT("CLEAR THE AREA"));
		}
		StartWave(); // no-op if the barracks already started it
		TryUnlock(); // everything may already be dead
	}
	else if (SpawnFrom.Num() == 0)
	{
		bLockEngaged = true; // (just "fired": this box only matters once)
		StartWave();
	}
	// A barracks wave without a lock zone ignores the box: the barracks starts it.
}

void AEnemySpawnTrigger::StartWave()
{
	if (bWaveStarted)
	{
		return;
	}
	bWaveStarted = true;

	// Barracks give a warning first (shutters up, lamps flashing), so the first enemy waits for it.
	float WarningTime = 0.f;
	for (AEnemyBarracks* Barracks : SpawnFrom)
	{
		if (Barracks)
		{
			Barracks->Alert();
			WarningTime = FMath::Max(WarningTime, Barracks->WarningTime);
		}
	}
	if (WarningTime > 0.f)
	{
		GetWorldTimerManager().SetTimer(SpawnTimer, this, &AEnemySpawnTrigger::SpawnNext, WarningTime, false);
	}
	else
	{
		SpawnNext();
	}
}

void AEnemySpawnTrigger::SpawnNext()
{
	if ((SpawnPoints.Num() == 0 && SpawnFrom.Num() == 0) || SpawnedCount >= EnemyCount)
	{
		return;
	}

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

	// From a barracks (taking turns), or at a spawn point.
	AConscriptCharacter* Enemy = nullptr;
	AEnemyBarracks* Barracks = SpawnFrom.Num() > 0 ? SpawnFrom[SpawnedCount % SpawnFrom.Num()].Get() : nullptr;
	if (Barracks)
	{
		Enemy = Barracks->SpawnEnemy(EnemyClass);
	}
	else if (SpawnPoints.Num() > 0)
	{
		const FVector Location = GetActorTransform().TransformPosition(SpawnPoints[SpawnedCount % SpawnPoints.Num()]);
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

		// Enemies face left (toward where Kade comes from); the AI turns them as needed.
		Enemy = GetWorld()->SpawnActor<AConscriptCharacter>(EnemyClass, Location, FRotator(0.f, 180.f, 0.f), Params);
	}

	if (Enemy)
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
	else
	{
		// That was the last one: the barracks can close once he is out.
		for (AEnemyBarracks* Each : SpawnFrom)
		{
			if (Each)
			{
				Each->EndWave();
			}
		}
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
