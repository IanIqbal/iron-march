// Iron March - Conscript enemy.

#include "ConscriptCharacter.h"

#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "ConscriptAIController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HealthComponent.h"
#include "IronMarchTypes.h"
#include "IronProjectile.h"
#include "ScrapPickup.h"
#include "Engine/World.h"

namespace
{
	const FLinearColor EnemyGunGrey(0.08f, 0.08f, 0.08f);
	const FLinearColor WarningRed(1.f, 0.f, 0.f);
}

AConscriptCharacter::AConscriptCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	// The AI controller is created automatically, whether the Conscript is placed in the level or spawned by a trigger.
	AIControllerClass = AConscriptAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	bUseControllerRotationYaw = false;

	// Same size as Kade (192 cm tall). The greybox body below assumes this height.
	GetCapsuleComponent()->InitCapsuleSize(34.f, 96.f);

	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->MaxWalkSpeed = 280.f;
	Move->GravityScale = 2.2f;
	Move->JumpZVelocity = 1000.f; // ~2.3 m: enough to hop crates, low walls and barrels
	Move->AirControl = 0.5f;
	Move->bOrientRotationToMovement = false;
	Move->SetPlaneConstraintEnabled(true);
	Move->SetPlaneConstraintNormal(FVector(0.f, 1.f, 0.f));
	Move->bSnapToPlaneAtStart = true;
	Move->GetNavAgentPropertiesRef().bCanCrouch = true;
	Move->SetCrouchedHalfHeight(55.f);

	Health = CreateDefaultSubobject<UHealthComponent>(TEXT("Health"));
	Health->MaxHealth = 60.f; // 3 rifle hits
	Health->Team = EIronTeam::Enemy;

	// Greybox body. The capsule is 192 cm tall, its centre is the actor location.
	USceneComponent* Root = GetCapsuleComponent();
	BodyMesh = IronMarch::CreateShape(this, TEXT("Body"), EIronShape::Cube, Root, FVector(0.f, 0.f, -21.f), FVector(0.5f, 0.35f, 1.5f));
	HeadMesh = IronMarch::CreateShape(this, TEXT("Head"), EIronShape::Sphere, Root, FVector(0.f, 0.f, 76.f), FVector(0.42f));
	AimPivot = CreateDefaultSubobject<USceneComponent>(TEXT("AimPivot"));
	AimPivot->SetupAttachment(Root);
	AimPivot->SetRelativeLocation(FVector(0.f, 0.f, 35.f));
	GunMesh = IronMarch::CreateShape(this, TEXT("Gun"), EIronShape::Cube, AimPivot, FVector(35.f, 0.f, 0.f), FVector(0.7f, 0.1f, 0.12f));

	ScrapClass = AScrapPickup::StaticClass();
}

void AConscriptCharacter::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	IronMarch::Paint(BodyMesh, UniformColor);
	IronMarch::Paint(HeadMesh, BeretColor);
	IronMarch::Paint(GunMesh, EnemyGunGrey);

	// The gun grows forward from the shoulder, so its centre is half its length out.
	GunMesh->SetRelativeScale3D(GunScale);
	GunMesh->SetRelativeLocation(FVector(GunScale.X * 50.f, 0.f, 0.f));
	MuzzleLength = GunScale.X * 100.f + 5.f;
}

void AConscriptCharacter::BeginPlay()
{
	Super::BeginPlay();

	// Characters normally bump into each other. Bullets still hit us: they look for the Pawn object type, not this response.
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, bBlocksOtherCharacters ? ECR_Block : ECR_Ignore);

	Health->OnDeath.AddDynamic(this, &AConscriptCharacter::HandleDeath);
}

void AConscriptCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (IsDead())
	{
		// Topple over in the play plane, then disappear.
		DeathTime += DeltaSeconds;
		const float Fall = FMath::Clamp(DeathTime / 0.3f, 0.f, 1.f) * 90.f;
		BodyMesh->SetRelativeRotation(FRotator(-Fall, 0.f, 0.f));
		return;
	}

	TelegraphTime = bTelegraphOn ? TelegraphTime + DeltaSeconds : 0.f;

	// Kneeling: shorter body, gun held low. Values are relative to the capsule centre,
	// which the engine lowers automatically when crouching.
	if (bIsCrouched)
	{
		BodyMesh->SetRelativeLocation(FVector(0.f, 0.f, -10.f));
		BodyMesh->SetRelativeScale3D(FVector(0.5f, 0.35f, 0.9f));
		HeadMesh->SetRelativeLocation(FVector(0.f, 0.f, 56.f));
		AimPivot->SetRelativeLocation(FVector(0.f, 0.f, 10.f));
	}
	else
	{
		BodyMesh->SetRelativeLocation(FVector(0.f, 0.f, -21.f));
		BodyMesh->SetRelativeScale3D(FVector(0.5f, 0.35f, 1.5f));
		HeadMesh->SetRelativeLocation(FVector(0.f, 0.f, 76.f));
		AimPivot->SetRelativeLocation(FVector(0.f, 0.f, 35.f));
	}
}

void AConscriptCharacter::SetAimDirection(const FVector& Direction)
{
	AimDirection = Direction.GetSafeNormal();
	AimPivot->SetWorldRotation(AimDirection.Rotation());
}

void AConscriptCharacter::FaceDirection(float Sign)
{
	SetActorRotation(FRotator(0.f, Sign >= 0.f ? 0.f : 180.f, 0.f));
}

void AConscriptCharacter::SetTelegraph(bool bOn)
{
	bTelegraphOn = bOn;
	IronMarch::Paint(GunMesh, bOn ? WarningRed : EnemyGunGrey);
}

void AConscriptCharacter::FireShot()
{
	if (IsDead())
	{
		return;
	}
	AIronProjectile::Fire(this, GetMuzzleLocation(), AimDirection, BulletDamage, BulletSpeed, BulletSize, FLinearColor(1.f, 0.25f, 0.f), ProjectileClass);
}

FVector AConscriptCharacter::GetMuzzleLocation() const
{
	return AimPivot->GetComponentLocation() + AimDirection * MuzzleLength;
}

TArray<UStaticMeshComponent*> AConscriptCharacter::DeathAttachedParts() const
{
	return { HeadMesh };
}

bool AConscriptCharacter::IsDead() const
{
	return Health->IsDead();
}

void AConscriptCharacter::HandleDeath(AController* Killer)
{
	SetTelegraph(false);
	GunMesh->SetVisibility(false);

	// Let the head topple together with the body (absolute scale keeps it round).
	for (UStaticMeshComponent* Part : DeathAttachedParts())
	{
		Part->SetUsingAbsoluteScale(true);
		Part->AttachToComponent(BodyMesh, FAttachmentTransformRules::KeepWorldTransform);
	}

	// Stop moving and stop blocking bullets and Kade.
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	DetachFromControllerPendingDestroy(); // the AI stops thinking
	SetLifeSpan(1.5f);
	DropScrap();
}

void AConscriptCharacter::DropScrap()
{
	if (!ScrapClass || ScrapValue <= 0)
	{
		return;
	}

	// Put the scrap on the floor under the body (enemies can die mid-jump or on a ledge).
	const FVector Start = GetActorLocation();
	FVector DropLocation = Start - FVector(0.f, 0.f, 60.f);
	FHitResult Hit;
	if (GetWorld()->LineTraceSingleByObjectType(Hit, Start, Start - FVector(0.f, 0.f, 2000.f), FCollisionObjectQueryParams(ECC_WorldStatic)))
	{
		DropLocation = Hit.ImpactPoint + FVector(0.f, 0.f, 35.f);
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (AScrapPickup* Scrap = GetWorld()->SpawnActor<AScrapPickup>(ScrapClass, DropLocation, FRotator::ZeroRotator, Params))
	{
		Scrap->Value = ScrapValue;
	}
}
