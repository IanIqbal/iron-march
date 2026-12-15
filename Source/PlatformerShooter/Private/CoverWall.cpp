// Iron March - cover wall.

#include "CoverWall.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "ConscriptCharacter.h"
#include "EngineUtils.h"
#include "IronMarchTypes.h"

namespace
{
	constexpr float CoverWallHeight = 110.f;    // a crouching enemy is 110 cm tall: fully hidden
	constexpr float CoverSpotGap = 45.f;        // from the wall's edge to the enemy's centre (capsule radius 34 + a little)
	const FLinearColor CoverSandDark(0.47f, 0.4f, 0.25f);
	const FLinearColor CoverSandLight(0.56f, 0.49f, 0.32f);
}

ACoverWall::ACoverWall()
{
	PrimaryActorTick.bCanEverTick = false;

	Base = CreateDefaultSubobject<USceneComponent>(TEXT("Base"));
	RootComponent = Base;

	// BlockAll = WorldStatic, which is what bullets stop on. Thin in Y: it only needs to cover the play plane.
	Blocker = CreateDefaultSubobject<UBoxComponent>(TEXT("Blocker"));
	Blocker->SetupAttachment(Base);
	Blocker->SetCollisionProfileName(TEXT("BlockAll"));
	Blocker->CanCharacterStepUpOn = ECB_No; // too tall to step onto: walk around it by jumping
	Blocker->ShapeColor = FColor::Yellow;

	// Two rows of sandbags; their size follows HalfWidth in OnConstruction.
	BagsLow  = IronMarch::CreateShape(this, TEXT("BagsLow"),  EIronShape::Cube, Base, FVector::ZeroVector, FVector::OneVector);
	BagsHigh = IronMarch::CreateShape(this, TEXT("BagsHigh"), EIronShape::Cube, Base, FVector::ZeroVector, FVector::OneVector);
}

void ACoverWall::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	const float Half = CoverWallHeight * 0.5f;
	Blocker->SetBoxExtent(FVector(HalfWidth, 35.f, Half));
	Blocker->SetRelativeLocation(FVector(0.f, 0.f, Half));

	// Lower row full width, upper row slightly narrower, like stacked bags.
	BagsLow->SetRelativeLocation(FVector(0.f, 0.f, Half * 0.5f));
	BagsLow->SetRelativeScale3D(FVector(HalfWidth * 2.f / 100.f, 0.75f, Half / 100.f));
	BagsHigh->SetRelativeLocation(FVector(0.f, 0.f, Half * 1.5f));
	BagsHigh->SetRelativeScale3D(FVector(HalfWidth * 1.8f / 100.f, 0.65f, Half / 100.f));
	IronMarch::Paint(BagsLow, CoverSandDark);
	IronMarch::Paint(BagsHigh, CoverSandLight);

	// Marker mode: no mesh and no collision; the crate or wall underneath does the blocking.
	BagsLow->SetVisibility(bShowSandbags);
	BagsHigh->SetVisibility(bShowSandbags);
	Blocker->SetCollisionEnabled(bShowSandbags ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
}

float ACoverWall::GetSpotX(int32 Side) const
{
	return GetActorLocation().X + (Side > 0 ? 1.f : -1.f) * (HalfWidth + CoverSpotGap);
}

bool ACoverWall::Protects(int32 Side, float PlayerX) const
{
	// The right-hand spot is safe while Kade is fully to the left of the wall, and the other way round.
	const float WallX = GetActorLocation().X;
	return Side > 0 ? PlayerX < WallX - HalfWidth : PlayerX > WallX + HalfWidth;
}

bool ACoverWall::IsSpotFree(int32 Side, const AConscriptCharacter* Asker) const
{
	const AConscriptCharacter* Occupant = Occupants[SpotIndex(Side)].Get();
	return !Occupant || Occupant == Asker || Occupant->IsDead(); // the dead give their spot back
}

bool ACoverWall::Claim(AConscriptCharacter* Enemy, int32 Side)
{
	if (!Enemy || !IsSpotFree(Side, Enemy))
	{
		return false;
	}
	Occupants[SpotIndex(Side)] = Enemy;
	return true;
}

void ACoverWall::Release(const AConscriptCharacter* Enemy)
{
	for (TWeakObjectPtr<AConscriptCharacter>& Occupant : Occupants)
	{
		if (Occupant.Get() == Enemy)
		{
			Occupant.Reset();
		}
	}
}

ACoverWall* ACoverWall::FindCover(const AConscriptCharacter* Enemy, float PlayerX, float MaxTravel,
	float MinDistance, float MaxDistance, int32& OutSide)
{
	if (!Enemy || !Enemy->GetWorld())
	{
		return nullptr;
	}
	const float EnemyX = Enemy->GetActorLocation().X;

	ACoverWall* Best = nullptr;
	float BestTravel = MaxTravel;
	for (TActorIterator<ACoverWall> It(Enemy->GetWorld()); It; ++It)
	{
		ACoverWall* Wall = *It;

		// The useful spot is the one on the far side from Kade.
		const int32 Side = PlayerX < Wall->GetActorLocation().X ? 1 : -1;
		if (!Wall->Protects(Side, PlayerX) || !Wall->IsSpotFree(Side, Enemy))
		{
			continue;
		}

		const float SpotX = Wall->GetSpotX(Side);
		const float DistanceToPlayer = FMath::Abs(SpotX - PlayerX);
		const float Travel = FMath::Abs(SpotX - EnemyX);
		const bool bSameSideAsEnemy = (SpotX - PlayerX) * (EnemyX - PlayerX) > 0.f; // never run past Kade to get there

		if (DistanceToPlayer >= MinDistance && DistanceToPlayer <= MaxDistance && bSameSideAsEnemy && Travel <= BestTravel)
		{
			Best = Wall;
			BestTravel = Travel;
			OutSide = Side;
		}
	}
	return Best;
}
