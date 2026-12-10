// Iron March - Conscript enemy.

#include "ConscriptCharacter.h"

#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "KadeAnimInstance.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"
#include "ConscriptAIController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HealthComponent.h"
#include "IronMarchTypes.h"
#include "IronProjectile.h"
#include "ScrapPickup.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	const FLinearColor EnemyGunGrey(0.08f, 0.08f, 0.08f);
	const FLinearColor WarningRed(1.f, 0.f, 0.f);

	// UE5 mannequin bones and material parameters.
	const FName SoldierHandBone(TEXT("hand_r"));
	const FName SoldierHeadBone(TEXT("head"));
	const FName MannequinTintParam(TEXT("Paint Tint"));
	const FName MannequinLogoParam(TEXT("LogoTint"));
	constexpr int32 MannequinHeadLegsSlot = 0;
	constexpr int32 MannequinTorsoSlot = 1;
}

AConscriptCharacter::AConscriptCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	// The AI controller is created automatically, whether the Conscript is placed in the level or spawned by a trigger.
	AIControllerClass = AConscriptAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	bUseControllerRotationYaw = false;

	// Same size as Kade (192 cm tall), so the mannequin fits the capsule.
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

	// --- Body: the same UE5 mannequin as Kade, on ACharacter's built-in Mesh component ---
	// It faces +Y with its origin at the feet, so turn it -90 and drop it to the capsule bottom.
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> SoldierMesh(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"));
	USkeletalMeshComponent* Body = GetMesh();
	Body->SetSkeletalMeshAsset(SoldierMesh.Object);
	Body->SetRelativeLocationAndRotation(FVector(0.f, 0.f, -96.f), FRotator(0.f, -90.f, 0.f));
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision); // bullets hit the capsule, not the mesh
	Body->SetGenerateOverlapEvents(false);
	Body->SetAnimationMode(EAnimationMode::AnimationBlueprint);
	Body->SetAnimInstanceClass(UKadeAnimInstance::StaticClass()); // shared C++ animation (idle/jog/kneel/aim/death)
	Body->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones; // the gun follows hand_r
	Animations = FKadeAnimSet::LoadMannequinRifleSet();

	// Helmet: what tells a soldier apart from Kade at a glance (Kade is bare-headed and white).
	// A flattened sphere on the crown reads as a beret/helmet. Values are in head-bone space (X runs up the head).
	HelmetMesh = IronMarch::CreateShape(this, TEXT("Helmet"), EIronShape::Sphere, Body, FVector(15.f, 1.f, 0.f), FVector(0.17f, 0.27f, 0.27f));
	HelmetMesh->SetupAttachment(Body, SoldierHeadBone);

	// The gun is held in the right hand (see Tick); its pivot turns to the aim direction.
	USceneComponent* Root = GetCapsuleComponent();
	AimPivot = CreateDefaultSubobject<USceneComponent>(TEXT("AimPivot"));
	AimPivot->SetupAttachment(Root);
	AimPivot->SetRelativeLocation(FVector(0.f, 0.f, 35.f));
	GunMesh = IronMarch::CreateShape(this, TEXT("Gun"), EIronShape::Cube, AimPivot, FVector(35.f, 0.f, 0.f), FVector(0.7f, 0.1f, 0.12f));

	ScrapClass = AScrapPickup::StaticClass();
}

void AConscriptCharacter::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplyUniform();
	IronMarch::Paint(HelmetMesh, BeretColor);
	IronMarch::Paint(GunMesh, EnemyGunGrey);

	// The gun grows forward from the shoulder, so its centre is half its length out.
	GunMesh->SetRelativeScale3D(GunScale);
	GunMesh->SetRelativeLocation(FVector(GunScale.X * 50.f, 0.f, 0.f));
	MuzzleLength = GunScale.X * 100.f + 5.f;
}

void AConscriptCharacter::BeginPlay()
{
	Super::BeginPlay();

	// Enemies bump into each other (Pawn = Block), so a group spreads out instead of stacking.
	// Bullets still hit us either way: they look for the Pawn object type, not this response.
	UCapsuleComponent* Capsule = GetCapsuleComponent();
	Capsule->SetCollisionResponseToChannel(ECC_Pawn, bBlocksOtherEnemies ? ECR_Block : ECR_Ignore);

	// Kade is a Pawn too, but he should keep walking through enemies: both sides ignore each other when moving.
	if (APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0))
	{
		Capsule->IgnoreActorWhenMoving(Player, true);
		if (UPrimitiveComponent* PlayerRoot = Cast<UPrimitiveComponent>(Player->GetRootComponent()))
		{
			PlayerRoot->IgnoreActorWhenMoving(this, true);
		}
	}

	Health->OnDeath.AddDynamic(this, &AConscriptCharacter::HandleDeath);
}

void AConscriptCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (IsDead())
	{
		return; // the death clip plays in UKadeAnimInstance
	}

	TelegraphTime = bTelegraphOn ? TelegraphTime + DeltaSeconds : 0.f;

	// Keep the gun in the right hand (kneeling is done by the animation). Its rotation still comes
	// from the aim direction, so shots go exactly where the AI aims.
	if (GetMesh()->DoesSocketExist(SoldierHandBone))
	{
		AimPivot->SetWorldLocation(GetMesh()->GetSocketLocation(SoldierHandBone));
	}
}

void AConscriptCharacter::ApplyUniform()
{
	// Each soldier gets its own copy of the mannequin materials, so Conscripts, Grenadiers and Snipers can differ.
	USkeletalMeshComponent* Body = GetMesh();
	if (!Body || Body->GetNumMaterials() < 2)
	{
		return;
	}
	if (UMaterialInstanceDynamic* Torso = Body->CreateDynamicMaterialInstance(MannequinTorsoSlot))
	{
		Torso->SetVectorParameterValue(MannequinTintParam, UniformColor);
		Torso->SetVectorParameterValue(MannequinLogoParam, BeretColor);
	}
	if (UMaterialInstanceDynamic* HeadLegs = Body->CreateDynamicMaterialInstance(MannequinHeadLegsSlot))
	{
		HeadLegs->SetVectorParameterValue(MannequinTintParam, UniformColor * 0.55f); // darker trousers and face
		HeadLegs->SetVectorParameterValue(MannequinLogoParam, BeretColor);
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

bool AConscriptCharacter::IsDead() const
{
	return Health->IsDead();
}

void AConscriptCharacter::HandleDeath(AController* Killer)
{
	SetTelegraph(false);
	GunMesh->SetVisibility(false); // the helmet stays on: it rides the head bone through the death clip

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
