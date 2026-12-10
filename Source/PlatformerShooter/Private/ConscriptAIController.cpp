// Iron March - Conscript AI.

#include "ConscriptAIController.h"

#include "ConscriptCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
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
	if (const AConscriptCharacter* Me = Cast<AConscriptCharacter>(InPawn))
	{
		PreferredRange = FMath::FRandRange(Me->PreferredRangeMin, Me->PreferredRangeMax);
	}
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
		StateTimer = Me ? Me->GetWarnTime() : 0.5f;
		if (Me)
		{
			if (Me->bFiresLow) { Me->Crouch(); }
			Me->SetTelegraph(true);
		}
		break;

	case EState::Burst:
		ShotsLeft = Me ? Me->GetBurstCount() : 1;
		StateTimer = 0.f; // first shot right away
		if (Me) { Me->SetTelegraph(false); }
		break;

	case EState::Cooldown:
		StateTimer = Me ? Me->GetCooldownTime() : 1.f;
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
	// Snipers keep tracking for the first part of the warning and lock only for the last AimLockTime seconds.
	const bool bStillTracking = State == EState::Warn && Me->AimLockTime >= 0.f && StateTimer > Me->AimLockTime;
	const bool bAimLocked = (State == EState::Warn || State == EState::Burst) && !bStillTracking;
	if (!bAimLocked)
	{
		Me->FaceDirection(SideToPlayer);

		// Aim at Kade's chest. Low shooters always fire straight ahead.
		const FVector ToChest = (Player->GetActorLocation() + FVector(0.f, 0.f, 30.f)) - Me->GetMuzzleLocation();
		FVector Aim = Me->bSnapAimToEightWay ? IronMarch::SnapToEightWay(ToChest) : ToChest.GetSafeNormal();
		if (Me->bFiresLow)
		{
			Aim = FVector(SideToPlayer, 0.f, 0.f);
		}
		Me->SetAimDirection(Aim);
	}

	const bool bCanSeePlayer = LineOfSightTo(Player);
	const bool bTooFar = DistanceX > PreferredRange || (bAdvanceUntilVisible && !bCanSeePlayer);
	const bool bCanWalk = (State == EState::Advance || State == EState::Cooldown) && !Me->bHoldsPosition;
	if (bCanWalk && bTooFar)
	{
		Me->AddMovementInput(FVector(SideToPlayer, 0.f, 0.f));

		// Trying to walk but standing still means something is in the way: hop over it.
		const bool bOnGround = Me->GetCharacterMovement()->IsMovingOnGround();
		const bool bStuck = bOnGround && FMath::Abs(Me->GetVelocity().X) < 20.f;
		StuckTime = bStuck ? StuckTime + DeltaSeconds : 0.f;
		if (StuckTime > StuckJumpDelay)
		{
			Me->Jump();
			StuckTime = 0.f;
		}
	}
	else
	{
		StuckTime = 0.f;
	}

	switch (State)
	{
	case EState::Advance:
		if (DistanceX <= Me->FireRange && bCanSeePlayer)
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
			StateTimer = Me->GetShotInterval();
			if (ShotsLeft <= 0)
			{
				Me->OnAttackFinished();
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
