// Iron March - enemy barracks.

#include "EnemyBarracks.h"

#include "Components/StaticMeshComponent.h"
#include "ConscriptAIController.h"
#include "ConscriptCharacter.h"
#include "EnemySpawnTrigger.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "IronMarchTypes.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	// Building layout, in cm relative to the actor (the actor sits on the play plane, Y = 0).
	// The building spans Y -700 (back) to -260 (front wall), so the play plane stays clear.
	constexpr float BarracksDoorHeight = 250.f;
	constexpr float BarracksFrontY = -270.f;      // centre of the front wall
	constexpr float BarracksDoorOpenTime = 0.4f;  // seconds for the shutter to roll fully up or down
	constexpr float BarracksLampBlink = 0.3f;     // seconds per on/off flash cycle
	constexpr float BarracksMarchTimeout = 4.f;   // if a marcher gets stuck, hand him to the AI anyway

	const FLinearColor BarracksOlive(0.26f, 0.28f, 0.16f);
	const FLinearColor BarracksRoofColour(0.16f, 0.15f, 0.13f);
	const FLinearColor BarracksConcrete(0.33f, 0.32f, 0.3f);
	const FLinearColor BarracksSteel(0.38f, 0.4f, 0.43f);
	const FLinearColor BarracksDark(0.02f, 0.02f, 0.02f);
	const FLinearColor BarracksLampRed(1.f, 0.04f, 0.02f);
}

AEnemyBarracks::AEnemyBarracks()
{
	PrimaryActorTick.bCanEverTick = true;

	Base = CreateDefaultSubobject<USceneComponent>(TEXT("Base"));
	RootComponent = Base;

	// Cube shapes are 100 cm, so scale = size / 100.
	// Floor: from the back wall to just short of the play plane (Kade's lane stays untouched).
	// Its top is 1 cm above the actor, so it never flickers against the level's own ground.
	Floor = IronMarch::CreateShape(this, TEXT("Floor"), EIronShape::Cube, Base, FVector(0.f, -370.f, -4.f), FVector(6.f, 6.6f, 0.1f));
	Floor->SetCollisionProfileName(TEXT("BlockAll")); // the only solid part: marchers need ground to walk on
	Floor->CanCharacterStepUpOn = ECB_Yes;

	// Walls have no collision (like all greybox shapes): enemies only ever walk out through the door.
	BackWall      = IronMarch::CreateShape(this, TEXT("BackWall"),      EIronShape::Cube, Base, FVector(0.f, -690.f, 180.f),   FVector(6.f, 0.2f, 3.6f));
	SideWallLeft  = IronMarch::CreateShape(this, TEXT("SideWallLeft"),  EIronShape::Cube, Base, FVector(-290.f, -480.f, 180.f), FVector(0.2f, 4.4f, 3.6f));
	SideWallRight = IronMarch::CreateShape(this, TEXT("SideWallRight"), EIronShape::Cube, Base, FVector(290.f, -480.f, 180.f),  FVector(0.2f, 4.4f, 3.6f));

	// Front wall: two pieces and a lintel around a 180 x 250 cm doorway.
	FrontWallLeft  = IronMarch::CreateShape(this, TEXT("FrontWallLeft"),  EIronShape::Cube, Base, FVector(-195.f, BarracksFrontY, 180.f), FVector(2.1f, 0.2f, 3.6f));
	FrontWallRight = IronMarch::CreateShape(this, TEXT("FrontWallRight"), EIronShape::Cube, Base, FVector(195.f, BarracksFrontY, 180.f),  FVector(2.1f, 0.2f, 3.6f));
	Lintel         = IronMarch::CreateShape(this, TEXT("Lintel"),         EIronShape::Cube, Base, FVector(0.f, BarracksFrontY, 305.f),    FVector(1.8f, 0.2f, 1.1f));
	Roof           = IronMarch::CreateShape(this, TEXT("Roof"),           EIronShape::Cube, Base, FVector(0.f, -480.f, 370.f),            FVector(6.4f, 4.8f, 0.2f));

	// The walls are "surfaces" for traces only (blood splatter looks for WorldStatic behind a shot soldier),
	// but never block anyone: they sit behind the play plane, and marchers only ever pass through the door.
	for (UStaticMeshComponent* Wall : { BackWall.Get(), SideWallLeft.Get(), SideWallRight.Get(), FrontWallLeft.Get(), FrontWallRight.Get(), Lintel.Get() })
	{
		Wall->SetCollisionProfileName(TEXT("BlockAll")); // WorldStatic, like the rest of the level
		Wall->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Wall->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	}

	// A black panel on the inside of the back wall: through the open door the barracks reads as dark inside.
	Doorway = IronMarch::CreateShape(this, TEXT("Doorway"), EIronShape::Cube, Base, FVector(0.f, -675.f, 125.f), FVector(1.8f, 0.05f, 2.5f));

	// The shutter sits just in front of the wall; Tick rolls it up by shrinking it toward the lintel.
	Shutter = IronMarch::CreateShape(this, TEXT("Shutter"), EIronShape::Cube, Base, FVector(0.f, -255.f, 125.f), FVector(1.8f, 0.06f, 2.5f));

	// The warning lamp over the door. Hidden until the barracks is alerted.
	Lamp = IronMarch::CreateShape(this, TEXT("Lamp"), EIronShape::Sphere, Base, FVector(0.f, -250.f, 290.f), FVector(0.35f));
	Lamp->SetVisibility(false);
}

void AEnemyBarracks::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	IronMarch::Paint(Floor, BarracksConcrete);
	IronMarch::Paint(BackWall, BarracksOlive);
	IronMarch::Paint(SideWallLeft, BarracksOlive);
	IronMarch::Paint(SideWallRight, BarracksOlive);
	IronMarch::Paint(FrontWallLeft, BarracksOlive);
	IronMarch::Paint(FrontWallRight, BarracksOlive);
	IronMarch::Paint(Lintel, BarracksOlive);
	IronMarch::Paint(Roof, BarracksRoofColour);
	IronMarch::Paint(Doorway, BarracksDark);
	IronMarch::Paint(Shutter, BarracksSteel);
	IronMarch::Paint(Lamp, BarracksLampRed);
}

// =============================================================================
// Called by the EnemySpawnTrigger
// =============================================================================

void AEnemyBarracks::Alert()
{
	bActive = true;
	bWaveEnding = false;
}

void AEnemyBarracks::EndWave()
{
	bWaveEnding = true;
}

void AEnemyBarracks::RegisterWave(AEnemySpawnTrigger* Wave)
{
	Waves.AddUnique(Wave);
}

AConscriptCharacter* AEnemyBarracks::SpawnEnemy(TSubclassOf<AConscriptCharacter> EnemyClass)
{
	if (!EnemyClass)
	{
		return nullptr;
	}
	Alert(); // in case nobody warned us first

	// Inside the building, facing the camera (actor yaw 0 faces +X, so +90 faces +Y, toward the camera).
	const FTransform SpawnTransform(FRotator(0.f, GetActorRotation().Yaw + 90.f, 0.f), GetActorTransform().TransformPosition(InsidePoint));

	// Deferred spawn, so we can switch off the play-plane lock BEFORE BeginPlay would snap him onto the plane.
	AConscriptCharacter* Enemy = GetWorld()->SpawnActorDeferred<AConscriptCharacter>(EnemyClass, SpawnTransform, nullptr, nullptr,
		ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	if (!Enemy)
	{
		return nullptr;
	}
	UCharacterMovementComponent* Move = Enemy->GetCharacterMovement();
	Move->SetPlaneConstraintEnabled(false);
	Move->bSnapToPlaneAtStart = false;
	Enemy->FinishSpawning(SpawnTransform);

	// The engine already snapped him onto the play plane while registering his components (that happens
	// inside SpawnActorDeferred, before we could switch the lock off), so put him back inside the building.
	Enemy->SetActorLocation(SpawnTransform.GetLocation(), false, nullptr, ETeleportType::TeleportPhysics);

	// Pause his brain while he marches out: no aiming, no shooting, no walking toward Kade.
	if (!Enemy->GetController())
	{
		Enemy->SpawnDefaultController();
	}
	if (AConscriptAIController* AI = Cast<AConscriptAIController>(Enemy->GetController()))
	{
		AI->BeginMarchOut();
	}

	FMarcher Marcher;
	Marcher.Enemy = Enemy;
	Marcher.NormalWalkSpeed = Move->MaxWalkSpeed;
	Move->MaxWalkSpeed = ExitSpeed;
	Marchers.Add(Marcher);
	return Enemy;
}

// =============================================================================
// Tick: shutter, lamp and the marchers
// =============================================================================

void AEnemyBarracks::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Kade close enough: start the waves that come out of here.
	if (!bProximityTriggered && Waves.Num() > 0)
	{
		const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
		if (Player && FMath::Abs(Player->GetActorLocation().X - GetActorLocation().X) <= ActivationDistance)
		{
			bProximityTriggered = true;
			for (const TWeakObjectPtr<AEnemySpawnTrigger>& Wave : Waves)
			{
				if (Wave.IsValid())
				{
					Wave->StartWave();
				}
			}
		}
	}

	// Walk every marcher toward the play plane; hand finished ones to their AI.
	for (int32 Index = Marchers.Num() - 1; Index >= 0; --Index)
	{
		bool bDone = false;
		UpdateMarcher(Marchers[Index], DeltaSeconds, bDone);
		if (bDone)
		{
			Marchers.RemoveAtSwap(Index);
		}
	}

	// The wave is over and everyone is out: shut up shop.
	if (bWaveEnding && Marchers.Num() == 0)
	{
		bActive = false;
		bWaveEnding = false;
	}

	// Shutter: roll up while active. It shrinks toward the lintel, keeping its top edge at the door top.
	DoorAlpha = FMath::FInterpConstantTo(DoorAlpha, bActive ? 1.f : 0.f, DeltaSeconds, 1.f / BarracksDoorOpenTime);
	const float ShutterHeight = FMath::Lerp(BarracksDoorHeight, 10.f, DoorAlpha);
	FVector ShutterScale = Shutter->GetRelativeScale3D();
	ShutterScale.Z = ShutterHeight / 100.f;
	Shutter->SetRelativeScale3D(ShutterScale);
	FVector ShutterLocation = Shutter->GetRelativeLocation();
	ShutterLocation.Z = BarracksDoorHeight - ShutterHeight * 0.5f;
	Shutter->SetRelativeLocation(ShutterLocation);

	// Lamp: flashes while active, off otherwise.
	LampTime = bActive ? LampTime + DeltaSeconds : 0.f;
	Lamp->SetVisibility(bActive && FMath::Fmod(LampTime, BarracksLampBlink) < BarracksLampBlink * 0.5f);
}

void AEnemyBarracks::UpdateMarcher(FMarcher& Marcher, float DeltaSeconds, bool& bOutDone)
{
	AConscriptCharacter* Enemy = Marcher.Enemy.Get();
	if (!Enemy || Enemy->IsDead())
	{
		bOutDone = true; // killed on the way out (a grenade through the door): nothing to hand over
		return;
	}

	// "Out" = reached the play plane, measured along the building's facing (toward the camera).
	const FVector OutDirection = GetActorTransform().TransformVectorNoScale(FVector(0.f, 1.f, 0.f));
	const float DistancePastPlane = FVector::DotProduct(Enemy->GetActorLocation() - GetActorLocation(), OutDirection);

	Marcher.Time += DeltaSeconds;
	if (DistancePastPlane >= 0.f || Marcher.Time > BarracksMarchTimeout)
	{
		ReleaseToAI(Marcher);
		bOutDone = true;
		return;
	}
	Enemy->AddMovementInput(OutDirection);
}

void AEnemyBarracks::ReleaseToAI(FMarcher& Marcher)
{
	AConscriptCharacter* Enemy = Marcher.Enemy.Get();
	if (!Enemy)
	{
		return;
	}

	// Back on the play plane, at his normal pace, like every other enemy.
	UCharacterMovementComponent* Move = Enemy->GetCharacterMovement();
	Move->StopMovementImmediately();
	Move->MaxWalkSpeed = Marcher.NormalWalkSpeed;
	Move->SetPlaneConstraintEnabled(true);
	Move->SnapUpdatedComponentToPlane();

	// Turn to face Kade, then wake the brain up.
	if (const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0))
	{
		Enemy->FaceDirection(Player->GetActorLocation().X - Enemy->GetActorLocation().X);
	}
	// Don't just stand in the doorway: head for cover, or fan out toward Kade.
	if (AConscriptAIController* AI = Cast<AConscriptAIController>(Enemy->GetController()))
	{
		AI->OnLeftBarracks(GetActorLocation().X);
	}
}
