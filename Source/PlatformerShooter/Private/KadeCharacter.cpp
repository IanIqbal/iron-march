// Iron March - Kade, the player character.

#include "KadeCharacter.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "HealthComponent.h"
#include "InputActionValue.h"
#include "IronExplosion.h"
#include "IronGrenade.h"
#include "IronMarchGameMode.h"
#include "IronMarchPlayerController.h"
#include "IronMarchTypes.h"
#include "IronProjectile.h"
#include "TimerManager.h"

namespace
{
	const FLinearColor FatiguesBlue(0.08f, 0.22f, 0.38f); // stands out against the olive enemies
	const FLinearColor Skin(0.75f, 0.52f, 0.38f);
	const FLinearColor HeadbandRed(0.7f, 0.05f, 0.05f);
	const FLinearColor GunGrey(0.1f, 0.1f, 0.1f);
	const FLinearColor TracerYellow(1.f, 0.85f, 0.2f);

	// Capsule sizes. Body part positions below are relative to the capsule centre.
	constexpr float StandingHalfHeight = 96.f;
	constexpr float CrouchedHalfHeight = 48.f;
}

// =============================================================================
// Setup
// =============================================================================

AKadeCharacter::AKadeCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(34.f, StandingHalfHeight);

	// Kade turns to face his aim direction himself (see UpdateAim), not the controller or movement.
	bUseControllerRotationYaw = false;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;

	// --- Movement: fast and snappy, no slow speed-up or slide-to-stop ---
	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->MaxWalkSpeed = 650.f;
	Move->MaxAcceleration = 8000.f;
	Move->BrakingDecelerationWalking = 8000.f;
	Move->GroundFriction = 12.f;
	Move->GravityScale = 2.2f;          // heavier gravity = less floaty jumps
	Move->JumpZVelocity = 1050.f;       // about 2.5 m jump height with this gravity
	Move->AirControl = 0.6f;            // "a little air control"
	Move->BrakingDecelerationFalling = 1500.f;
	Move->bOrientRotationToMovement = false;
	Move->GetNavAgentPropertiesRef().bCanCrouch = true;
	Move->SetCrouchedHalfHeight(CrouchedHalfHeight);

	// Keep Kade on the 2D play plane (Y = 0).
	Move->SetPlaneConstraintEnabled(true);
	Move->SetPlaneConstraintNormal(FVector(0.f, 1.f, 0.f));
	Move->bSnapToPlaneAtStart = true;

	JumpMaxHoldTime = 0.f; // fixed jump height: tapping or holding jumps the same

	// --- Side-on camera ---
	// "Absolute rotation" means the boom ignores Kade turning around; it always looks from the same side.
	// Yaw -90 puts the camera on the +Y side looking toward -Y, so +X is "right" on screen.
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(GetCapsuleComponent());
	CameraBoom->SetUsingAbsoluteRotation(true);
	CameraBoom->SetRelativeRotation(FRotator(-4.f, -90.f, 0.f));
	CameraBoom->TargetArmLength = CameraDistance;
	CameraBoom->bDoCollisionTest = false;   // never zoom in because of walls
	CameraBoom->bEnableCameraLag = true;    // smooth follow
	CameraBoom->CameraLagSpeed = 10.f;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	Camera->SetFieldOfView(60.f);
	Camera->bUsePawnControlRotation = false;

	// --- Health ---
	Health = CreateDefaultSubobject<UHealthComponent>(TEXT("Health"));
	Health->MaxHealth = 100.f;
	Health->Team = EIronTeam::Player;

	// --- Greybox body ---
	USceneComponent* Root = GetCapsuleComponent();
	BodyMesh     = IronMarch::CreateShape(this, TEXT("Body"),     EIronShape::Cube,     Root, FVector(0.f, 0.f, -21.f), FVector(0.5f, 0.35f, 1.5f));
	HeadMesh     = IronMarch::CreateShape(this, TEXT("Head"),     EIronShape::Sphere,   Root, FVector(0.f, 0.f, 76.f),  FVector(0.42f));
	HeadbandMesh = IronMarch::CreateShape(this, TEXT("Headband"), EIronShape::Cylinder, Root, FVector(0.f, 0.f, 84.f),  FVector(0.44f, 0.44f, 0.07f));

	AimPivot = CreateDefaultSubobject<USceneComponent>(TEXT("AimPivot"));
	AimPivot->SetupAttachment(Root);
	AimPivot->SetRelativeLocation(FVector(0.f, 0.f, 35.f));
	GunMesh = IronMarch::CreateShape(this, TEXT("Gun"), EIronShape::Cube, AimPivot, FVector(35.f, 0.f, 0.f), FVector(0.7f, 0.1f, 0.12f));
}

void AKadeCharacter::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	CameraBoom->TargetArmLength = CameraDistance;
	IronMarch::Paint(BodyMesh, FatiguesBlue);
	IronMarch::Paint(HeadMesh, Skin);
	IronMarch::Paint(HeadbandMesh, HeadbandRed);
	IronMarch::Paint(GunMesh, GunGrey);
}

void AKadeCharacter::BeginPlay()
{
	Super::BeginPlay();

	AmmoInMagazine = MagazineSize;
	Grenades = StartingGrenades;
	Health->OnDeath.AddDynamic(this, &AKadeCharacter::HandleDeath);
}

void AKadeCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	// The input assets are set in BP_Kade's class defaults. Without them Kade can't be controlled.
	if (!InputMapping)
	{
		UE_LOG(LogTemp, Error, TEXT("%s has no InputMapping set. Assign IMC_IronMarch in BP_Kade's class defaults."), *GetName());
		return;
	}

	// Switch the controls on for this player. Clearing first stops old mappings from stacking up on respawn.
	if (const APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			Subsystem->ClearAllMappings();
			Subsystem->AddMappingContext(InputMapping, 0);
		}
	}

	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!Input)
	{
		UE_LOG(LogTemp, Error, TEXT("Iron March needs Enhanced Input (Project Settings > Input > Default Input Component Class)."));
		return;
	}

	// "Triggered" fires every frame while held; "Completed" fires once on release (with a zero value).
	Input->BindAction(MoveAction,    ETriggerEvent::Triggered, this, &AKadeCharacter::OnMove);
	Input->BindAction(MoveAction,    ETriggerEvent::Completed, this, &AKadeCharacter::OnMove);
	Input->BindAction(AimAction,     ETriggerEvent::Triggered, this, &AKadeCharacter::OnAimStick);
	Input->BindAction(AimAction,     ETriggerEvent::Completed, this, &AKadeCharacter::OnAimStick);
	Input->BindAction(JumpAction,    ETriggerEvent::Started,   this, &AKadeCharacter::OnJumpPressed);
	Input->BindAction(JumpAction,    ETriggerEvent::Completed, this, &AKadeCharacter::OnJumpReleased);
	Input->BindAction(CrouchAction,  ETriggerEvent::Started,   this, &AKadeCharacter::OnCrouchPressed);
	Input->BindAction(CrouchAction,  ETriggerEvent::Completed, this, &AKadeCharacter::OnCrouchReleased);
	Input->BindAction(FireAction,    ETriggerEvent::Started,   this, &AKadeCharacter::OnFirePressed);
	Input->BindAction(FireAction,    ETriggerEvent::Completed, this, &AKadeCharacter::OnFireReleased);
	Input->BindAction(GrenadeAction, ETriggerEvent::Started,   this, &AKadeCharacter::OnGrenadePressed);
	Input->BindAction(ReloadAction,  ETriggerEvent::Started,   this, &AKadeCharacter::OnReloadPressed);
	Input->BindAction(AimLockAction, ETriggerEvent::Started,   this, &AKadeCharacter::OnAimLockPressed);
	Input->BindAction(AimLockAction, ETriggerEvent::Completed, this, &AKadeCharacter::OnAimLockReleased);
}

// =============================================================================
// Input handlers - they only record what the player wants; Tick acts on it.
// =============================================================================

void AKadeCharacter::OnMove(const FInputActionValue& Value)     { MoveInput = Value.Get<FVector2D>(); }
void AKadeCharacter::OnAimStick(const FInputActionValue& Value) { AimStickInput = Value.Get<FVector2D>(); }
void AKadeCharacter::OnFirePressed()     { bWantsToFire = true; }
void AKadeCharacter::OnFireReleased()    { bWantsToFire = false; }
void AKadeCharacter::OnAimLockPressed()  { bAimLocked = true; }
void AKadeCharacter::OnAimLockReleased() { bAimLocked = false; }
void AKadeCharacter::OnReloadPressed()   { StartReload(); }

void AKadeCharacter::OnJumpPressed()
{
	if (bIsCrouched)
	{
		UnCrouch(); // jumping from a crouch stands you up first
	}
	Jump();
}

void AKadeCharacter::OnJumpReleased()
{
	StopJumping();
}

void AKadeCharacter::OnCrouchPressed()
{
	bCrouchHeld = true;
	if (GetCharacterMovement()->IsMovingOnGround())
	{
		Crouch();
	}
}

void AKadeCharacter::OnCrouchReleased()
{
	bCrouchHeld = false;
	UnCrouch();
}

void AKadeCharacter::OnGrenadePressed()
{
	if (IsDead() || Grenades <= 0 || GrenadeCooldown > 0.f)
	{
		return;
	}

	// Lob it upward along the aim, unless aiming down (then just drop it).
	FVector ThrowDirection = AimDirection;
	if (ThrowDirection.Z > -0.5f)
	{
		ThrowDirection = (ThrowDirection + FVector(0.f, 0.f, 0.6f)).GetSafeNormal();
	}
	// Add some of Kade's running speed so grenades don't feel slow when thrown on the move.
	const FVector Velocity = ThrowDirection * ThrowSpeed + FVector(GetVelocity().X * 0.5f, 0.f, 0.f);

	AIronGrenade::Throw(this, GetMuzzleLocation(), Velocity, GrenadeClass);
	--Grenades;
	GrenadeCooldown = ThrowCooldown;
}

// =============================================================================
// Every frame
// =============================================================================

void AKadeCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (IsDead())
	{
		// Fall over backwards in the play plane.
		DeathTime += DeltaSeconds;
		const float Fall = FMath::Clamp(DeathTime / 0.35f, 0.f, 1.f) * 90.f;
		BodyMesh->SetRelativeRotation(FRotator(Fall, 0.f, 0.f));
		return;
	}

	// If crouch is held while in the air, crouch as soon as we land.
	if (bCrouchHeld && !bIsCrouched && GetCharacterMovement()->IsMovingOnGround())
	{
		Crouch();
	}

	UpdateAim();
	UpdateMovement();
	UpdateBodyPose();
	UpdateCamera(DeltaSeconds);
	UpdateFiring(DeltaSeconds);
	GrenadeCooldown = FMath::Max(GrenadeCooldown - DeltaSeconds, 0.f);
}

void AKadeCharacter::UpdateAim()
{
	const AIronMarchPlayerController* PC = Cast<AIronMarchPlayerController>(GetController());
	FVector Desired = FVector::ZeroVector;

	if (AimStickInput.Size() > 0.3f)
	{
		// 1) Right stick.
		Desired = FVector(AimStickInput.X, 0.f, AimStickInput.Y);
	}
	else if (PC && PC->IsUsingMouseAim())
	{
		// 2) Mouse cursor.
		PC->GetMouseAimDirection(AimPivot->GetComponentLocation(), Desired);
	}
	else
	{
		// 3) Classic run-and-gun: the move stick / WASD also points the gun.
		const float X = FMath::Abs(MoveInput.X) > 0.3f ? FMath::Sign(MoveInput.X) : 0.f;
		float Z = FMath::Abs(MoveInput.Y) > 0.5f ? FMath::Sign(MoveInput.Y) : 0.f;

		// On the ground, "down" doesn't aim at your own feet (crouch has its own button).
		// Hold aim-lock to aim diagonally down while standing.
		if (Z < 0.f && GetCharacterMovement()->IsMovingOnGround() && !bAimLocked)
		{
			Z = 0.f;
		}
		Desired = FVector(X, 0.f, Z);
		if (Desired.IsNearlyZero())
		{
			Desired = FVector(Facing, 0.f, 0.f);
		}
	}

	if (!Desired.IsNearlyZero())
	{
		AimDirection = IronMarch::SnapToEightWay(Desired);
	}

	// Face the way we aim. When aiming straight up or down, face the way we're running.
	if (FMath::Abs(AimDirection.X) > 0.1f)
	{
		Facing = FMath::Sign(AimDirection.X);
	}
	else if (FMath::Abs(MoveInput.X) > 0.3f)
	{
		Facing = FMath::Sign(MoveInput.X);
	}

	SetActorRotation(FRotator(0.f, Facing > 0.f ? 0.f : 180.f, 0.f));
	AimPivot->SetWorldRotation(AimDirection.Rotation());
}

void AKadeCharacter::UpdateMovement()
{
	// Crouching = standing still and ducking. Aim-lock = plant your feet (only on the ground).
	const bool bPlanted = bIsCrouched || (bAimLocked && GetCharacterMovement()->IsMovingOnGround());
	if (!bPlanted && FMath::Abs(MoveInput.X) > 0.1f)
	{
		AddMovementInput(FVector(1.f, 0.f, 0.f), MoveInput.X);
	}
}

void AKadeCharacter::UpdateBodyPose()
{
	// When crouched the engine shrinks the capsule to half height, so we shrink the greybox body to match.
	if (bIsCrouched)
	{
		BodyMesh->SetRelativeLocation(FVector(0.f, 0.f, -8.f));
		BodyMesh->SetRelativeScale3D(FVector(0.5f, 0.35f, 0.8f));
		HeadMesh->SetRelativeLocation(FVector(0.f, 0.f, 53.f));
		HeadbandMesh->SetRelativeLocation(FVector(0.f, 0.f, 61.f));
		AimPivot->SetRelativeLocation(FVector(0.f, 0.f, 12.f));
	}
	else
	{
		BodyMesh->SetRelativeLocation(FVector(0.f, 0.f, -21.f));
		BodyMesh->SetRelativeScale3D(FVector(0.5f, 0.35f, 1.5f));
		HeadMesh->SetRelativeLocation(FVector(0.f, 0.f, 76.f));
		HeadbandMesh->SetRelativeLocation(FVector(0.f, 0.f, 84.f));
		AimPivot->SetRelativeLocation(FVector(0.f, 0.f, 35.f));
	}
}

void AKadeCharacter::UpdateCamera(float DeltaSeconds)
{
	// Slide the camera ahead of Kade in the direction he faces.
	CurrentLookAhead = FMath::FInterpTo(CurrentLookAhead, Facing * LookAheadDistance, DeltaSeconds, LookAheadSpeed);
	CameraBoom->TargetOffset = FVector(CurrentLookAhead, 0.f, 120.f);
}

// =============================================================================
// Rifle
// =============================================================================

void AKadeCharacter::UpdateFiring(float DeltaSeconds)
{
	FireCooldown = FMath::Max(FireCooldown - DeltaSeconds, 0.f);
	if (!bWantsToFire || bReloading || FireCooldown > 0.f)
	{
		return;
	}
	if (AmmoInMagazine <= 0)
	{
		StartReload();
		return;
	}
	FireOneShot();
	FireCooldown = FireInterval;
}

void AKadeCharacter::FireOneShot()
{
	// A little random spread so automatic fire looks alive; still clearly along the 8-way aim.
	const FVector Direction = IronMarch::RotateInPlane(AimDirection, FMath::FRandRange(-SpreadDegrees, SpreadDegrees));
	const FVector Muzzle = GetMuzzleLocation();

	AIronProjectile::Fire(this, Muzzle, Direction, BulletDamage, BulletSpeed, 1.f, TracerYellow, ProjectileClass);
	AIronExplosion::SpawnEffect(GetWorld(), Muzzle, 18.f, TracerYellow, 0.05f); // muzzle flash

	--AmmoInMagazine;
	if (AmmoInMagazine <= 0)
	{
		StartReload(); // auto-reload when empty
	}
}

void AKadeCharacter::StartReload()
{
	if (bReloading || AmmoInMagazine >= MagazineSize || IsDead())
	{
		return;
	}
	bReloading = true;
	GetWorldTimerManager().SetTimer(ReloadTimer, this, &AKadeCharacter::FinishReload, ReloadTime, false);
}

void AKadeCharacter::FinishReload()
{
	bReloading = false;
	AmmoInMagazine = MagazineSize; // infinite reserve ammo: the magazine just refills
}

FVector AKadeCharacter::GetMuzzleLocation() const
{
	return AimPivot->GetComponentLocation() + AimDirection * 75.f;
}

TArray<UStaticMeshComponent*> AKadeCharacter::DeathAttachedParts() const
{
	return { HeadMesh, HeadbandMesh };
}

bool AKadeCharacter::IsDead() const
{
	return Health && Health->IsDead();
}

// =============================================================================
// Death
// =============================================================================

void AKadeCharacter::HandleDeath(AController* Killer)
{
	bWantsToFire = false;
	GetWorldTimerManager().ClearTimer(ReloadTimer);
	GunMesh->SetVisibility(false);

	// Let the head topple together with the body (absolute scale keeps it round).
	for (UStaticMeshComponent* Part : DeathAttachedParts())
	{
		Part->SetUsingAbsoluteScale(true);
		Part->AttachToComponent(BodyMesh, FAttachmentTransformRules::KeepWorldTransform);
	}

	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		DisableInput(PC);
	}

	if (AIronMarchGameMode* GameMode = GetWorld()->GetAuthGameMode<AIronMarchGameMode>())
	{
		GameMode->OnPlayerDied();
	}
}
