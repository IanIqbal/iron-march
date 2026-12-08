// Iron March - Conscript AI.

#include "ConscriptAIController.h"

#include "ConscriptCharacter.h"
#include "HealthComponent.h"
#include "IronMarchTypes.h"
#include "Kismet/GameplayStatics.h"

AConscriptAIController::AConscriptAIController()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AConscriptAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	PreferredRange = FMath::FRandRange(550.f, 1000.f);
	EnterState(EState::Advance);
}

void AConscriptAIController::EnterState(EState NewState)
{
	State = NewState;
	AConscriptCharacter* Me = Cast<AConscriptCharacter>(GetPawn());

	switch (NewState)
	{
	case EState::Advance:
		if (Me) { Me->UnCrouch(); }
		break;

	case EState::Warn:
		StateTimer = WarnTime;
		if (Me)
		{
			if (Me->bFiresLow) { Me->Crouch(); }
			Me->SetTelegraph(true);
		}
		break;

	case EState::Burst:
		ShotsLeft = BurstCount;
		StateTimer = 0.f; // first shot right away
		if (Me) { Me->SetTelegraph(false); }
		break;

	case EState::Cooldown:
		StateTimer = FMath::FRandRange(CooldownMin, CooldownMax);
		if (Me) { Me->UnCrouch(); }
		break;
	}
}

void AConscriptAIController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	AConscriptCharacter* Me = Cast<AConscriptCharacter>(GetPawn());
	APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Me || Me->IsDead() || !Player)
	{
		return;
	}

	// Kade is dead: stand still and stop shooting.
	const UHealthComponent* PlayerHealth = Player->FindComponentByClass<UHealthComponent>();
	if (PlayerHealth && PlayerHealth->IsDead())
	{
		Me->SetTelegraph(false);
		return;
	}

	const FVector ToPlayer = Player->GetActorLocation() - Me->GetActorLocation();
	const float DistanceX = FMath::Abs(ToPlayer.X);
	const float SideToPlayer = ToPlayer.X >= 0.f ? 1.f : -1.f;
	StateTimer -= DeltaSeconds;

	// While warning and firing, the aim is locked so the player can read and dodge it.
	const bool bAimLocked = (State == EState::Warn || State == EState::Burst);
	if (!bAimLocked)
	{
		Me->FaceDirection(SideToPlayer);

		// Aim at Kade's chest, snapped to 8 directions. Low shooters always fire straight ahead.
		const FVector ToChest = (Player->GetActorLocation() + FVector(0.f, 0.f, 30.f)) - Me->GetMuzzleLocation();
		const FVector Aim = Me->bFiresLow ? FVector(SideToPlayer, 0.f, 0.f) : IronMarch::SnapToEightWay(ToChest);
		Me->SetAimDirection(Aim);
	}

	const bool bCanWalk = (State == EState::Advance || State == EState::Cooldown);
	if (bCanWalk && DistanceX > PreferredRange)
	{
		Me->AddMovementInput(FVector(SideToPlayer, 0.f, 0.f));
	}

	switch (State)
	{
	case EState::Advance:
		if (DistanceX <= FireRange && LineOfSightTo(Player))
		{
			EnterState(EState::Warn);
		}
		break;

	case EState::Warn:
		if (StateTimer <= 0.f)
		{
			EnterState(EState::Burst);
		}
		break;

	case EState::Burst:
		if (StateTimer <= 0.f)
		{
			Me->FireShot();
			--ShotsLeft;
			StateTimer = ShotInterval;
			if (ShotsLeft <= 0)
			{
				EnterState(EState::Cooldown);
			}
		}
		break;

	case EState::Cooldown:
		if (StateTimer <= 0.f)
		{
			EnterState(EState::Advance);
		}
		break;
	}
}
