// Iron March - Conscript AI.

#include "ConscriptAIController.h"

#include "ConscriptCharacter.h"
#include "CoverWall.h"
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
		bAwake = Me->WaitForPlayerDistance <= 0.f;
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
		// Behind cover he stays down between attacks; in the open he stands.
		if (Me) { bInCover ? Me->Crouch() : Me->UnCrouch(); }
		break;

	case EState::Warn:
		StateTimer = Me ? Me->GetWarnTime() : 0.5f;
		if (Me)
		{
			// Pop up from cover to shoot (a low shot would only hit the sandbags).
			(Me->bFiresLow && !bInCover) ? Me->Crouch() : Me->UnCrouch();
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
		if (Me) { bInCover ? Me->Crouch() : Me->UnCrouch(); }
		break;
	}
}

void AConscriptAIController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	AConscriptCharacter* Me = Cast<AConscriptCharacter>(GetPawn());
	APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Me || Me->IsDead() || !Player || bMarchingOut)
	{
		return; // (while marching out of a barracks, the barracks moves him)
	}

	// A placed guard stays put, doing nothing, until Kade comes close.
	if (!bAwake)
	{
		if (FMath::Abs(Player->GetActorLocation().X - Me->GetActorLocation().X) > Me->WaitForPlayerDistance)
		{
			return;
		}
		bAwake = true;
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

		// Aim at Kade's chest from any angle (360 degrees), unless this enemy type snaps to 8 directions.
		// Low shooters always fire straight ahead.
		const FVector ToChest = (Player->GetActorLocation() + FVector(0.f, 0.f, 30.f)) - Me->GetMuzzleLocation();
		FVector Aim = Me->bSnapAimToEightWay ? IronMarch::SnapToEightWay(ToChest) : ToChest.GetSafeNormal();
		if (Me->bFiresLow)
		{
			Aim = FVector(SideToPlayer, 0.f, 0.f);
		}
		Me->SetAimDirection(Aim);
	}

	const float PlayerX = Player->GetActorLocation().X;
	const float MyX = Me->GetActorLocation().X;
	const bool bCanWalk = (State == EState::Advance || State == EState::Cooldown) && !Me->bHoldsPosition;

	// --- Cover upkeep ---
	// Kade got past the wall (or right on top of us): the spot is no use any more.
	if (Cover.IsValid() && (!Cover->Protects(CoverSide, PlayerX) || DistanceX < CoverMinDistance * 0.5f))
	{
		LeaveCover();
	}
	CoverSearchTimer -= DeltaSeconds;
	if (bUsesCover && !Cover.IsValid() && bCanWalk && CoverSearchTimer <= 0.f)
	{
		CoverSearchTimer = CoverSearchInterval;
		TryTakeCover(Me, PlayerX);
	}

	// --- Where to walk ---
	// A cover spot or a rally spot comes first; otherwise the usual guard-or-advance rule.
	const bool bHasGoal = (Cover.IsValid() && !bInCover) || bHasMoveGoal;
	if (bHasGoal)
	{
		const float GoalX = (Cover.IsValid() && !bInCover) ? Cover->GetSpotX(CoverSide) : MoveGoalX;
		MoveGoalTime += DeltaSeconds;
		if (FMath::Abs(GoalX - MyX) < 15.f)
		{
			// Arrived. At a cover spot: get down behind it.
			if (Cover.IsValid())
			{
				bInCover = true;
				if (State == EState::Advance || State == EState::Cooldown) { Me->Crouch(); }
			}
			bHasMoveGoal = false;
			MoveGoalTime = 0.f;
			StuckTime = 0.f;
		}
		else if (MoveGoalTime > MoveGoalTimeout)
		{
			// Can't get there: fight from here instead.
			LeaveCover();
			bHasMoveGoal = false;
			MoveGoalTime = 0.f;
		}
		else if (bCanWalk)
		{
			WalkToward(Me, GoalX > MyX ? 1.f : -1.f, DeltaSeconds);
		}
	}

	// In cover he can always "see" Kade: standing up for the attack gives him the view.
	const bool bCanSeePlayer = bInCover ? DistanceX <= Me->FireRange : LineOfSightTo(Player);

	if (!bHasGoal && !bInCover)
	{
		// Guarding: if Kade is in view and within shooting distance, stay put and shoot from here.
		// Only walk when he is out of sight or out of range (PreferredRange is where a walking enemy stops).
		const bool bHasShot = bCanSeePlayer && DistanceX <= Me->FireRange;
		const bool bTooFar = !bHasShot && (DistanceX > PreferredRange || (bAdvanceUntilVisible && !bCanSeePlayer));
		if (bCanWalk && bTooFar)
		{
			WalkToward(Me, SideToPlayer, DeltaSeconds);
		}
		else
		{
			StuckTime = 0.f;
		}
	}

	// Still running to a spot: no attacking on the way (run first, shoot from cover).
	const bool bOnTheMove = (Cover.IsValid() && !bInCover) || bHasMoveGoal;

	switch (State)
	{
	case EState::Advance:
		if (!bOnTheMove && DistanceX <= Me->FireRange && bCanSeePlayer)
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

// =============================================================================
// Walking, cover and barracks
// =============================================================================

void AConscriptAIController::WalkToward(AConscriptCharacter* Me, float Direction, float DeltaSeconds)
{
	Me->AddMovementInput(FVector(Direction, 0.f, 0.f));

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

bool AConscriptAIController::TryTakeCover(AConscriptCharacter* Me, float PlayerX)
{
	int32 Side = 0;
	ACoverWall* Found = ACoverWall::FindCover(Me, PlayerX, CoverSearchDistance, CoverMinDistance, Me->FireRange, Side);
	if (!Found || !Found->Claim(Me, Side))
	{
		return false;
	}
	Cover = Found;
	CoverSide = Side;
	bInCover = false; // on his way
	bHasMoveGoal = false;
	MoveGoalTime = 0.f;
	Me->bFiresLow = false; // a kneeling shot from behind sandbags would only hit the sandbags
	return true;
}

void AConscriptAIController::LeaveCover()
{
	AConscriptCharacter* Me = Cast<AConscriptCharacter>(GetPawn());
	if (ACoverWall* Wall = Cover.Get())
	{
		Wall->Release(Me);
	}
	if (bInCover && Me && (State == EState::Advance || State == EState::Cooldown))
	{
		Me->UnCrouch();
	}
	Cover.Reset();
	bInCover = false;
	MoveGoalTime = 0.f;
}

void AConscriptAIController::OnLeftBarracks(float DoorX)
{
	AConscriptCharacter* Me = Cast<AConscriptCharacter>(GetPawn());
	const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Me || !Player)
	{
		bMarchingOut = false;
		return;
	}
	const float PlayerX = Player->GetActorLocation().X;
	CoverSearchTimer = CoverSearchInterval;
	bMarchingOut = false; // the AI is in charge again
	bAwake = true;

	// Best case: dive straight into cover.
	if (bUsesCover && !Me->bHoldsPosition && TryTakeCover(Me, PlayerX))
	{
		return;
	}

	// No free cover: a few random steps toward Kade, so each one ends up somewhere different.
	const float Side = PlayerX >= DoorX ? 1.f : -1.f;
	float Goal = DoorX + Side * FMath::FRandRange(200.f, 450.f);
	Goal = Side > 0.f ? FMath::Min(Goal, PlayerX - 200.f) : FMath::Max(Goal, PlayerX + 200.f); // never onto Kade
	if ((Goal - DoorX) * Side > 0.f)
	{
		bHasMoveGoal = true;
		MoveGoalX = Goal;
		MoveGoalTime = 0.f;
	}
}
