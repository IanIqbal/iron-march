// Iron March - Kade, the player character.

#include "KadeCharacter.h"

#include "Camera/CameraComponent.h"
#include "Animation/AnimSequence.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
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
#include "IronMarchHUD.h"
#include "IronMarchTypes.h"
#include "IronWeaponComponent.h"
#include "IronWeaponData.h"
#include "KadeAnimInstance.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"
#include "Workbench.h"

namespace
{
	// Capsule sizes. The gun pivot position below is relative to the capsule centre.
	constexpr float StandingHalfHeight = 96.f;
	constexpr float CrouchedHalfHeight = 48.f;

	// The bone the gun is held by (UE5 mannequin).

	// Throw clip fades (real seconds): quick in, a little softer out.
	constexpr float KadeThrowFadeIn = 0.06f;
	constexpr float KadeThrowFadeOut = 0.15f;

	const TCHAR* const MannequinAnims = TEXT("/Game/Characters/Mannequins/Anims/");

	/** Loads a default clip from the mannequin pack. Only valid inside a constructor. */
	UAnimSequence* FindMannequinAnim(const FString& RelativePath)
	{
		const FString Name = FPaths::GetBaseFilename(RelativePath);
		ConstructorHelpers::FObjectFinder<UAnimSequence> Finder(*(FString(MannequinAnims) + RelativePath + TEXT(".") + Name));
		return Finder.Object;
	}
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

	// --- Body: the UE5 mannequin ("Manny") on ACharacter's built-in Mesh component ---
	// The mannequin faces +Y and has its origin at the feet, so turn it -90 and drop it to the capsule bottom.
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> MannyMesh(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"));
	USkeletalMeshComponent* Body = GetMesh();
	Body->SetSkeletalMeshAsset(MannyMesh.Object);
	Body->SetRelativeLocationAndRotation(FVector(0.f, 0.f, -StandingHalfHeight), FRotator(0.f, -90.f, 0.f));
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision); // bullets hit the capsule, not the mesh
	Body->SetGenerateOverlapEvents(false);
	Body->SetAnimationMode(EAnimationMode::AnimationBlueprint);
	Body->SetAnimInstanceClass(UKadeAnimInstance::StaticClass()); // pure C++ animation, see KadeAnimInstance.h
	Body->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones; // the gun follows hand_r

	// Default clips (rifle set). BP_Kade can override any of these under Iron March > Animation.
	Animations.Idle        = FindMannequinAnim(TEXT("Rifle/MF_Rifle_Idle_ADS"));
	Animations.JogForward  = FindMannequinAnim(TEXT("Rifle/Jog/MF_Rifle_Jog_Fwd"));
	Animations.JogBackward = FindMannequinAnim(TEXT("Rifle/Jog/MF_Rifle_Jog_Bwd"));
	Animations.JumpStart   = FindMannequinAnim(TEXT("Rifle/Jump/MM_Rifle_Jump_Start"));
	Animations.FallLoop    = FindMannequinAnim(TEXT("Rifle/Jump/MM_Rifle_Jump_Fall_Loop"));
	Animations.Land        = FindMannequinAnim(TEXT("Rifle/Jump/MM_Rifle_Jump_Fall_Land"));
	Animations.AimUp       = FindMannequinAnim(TEXT("Rifle/AIM/MM_Rifle_Idle_ADS_AO_CU"));
	Animations.AimCenter   = FindMannequinAnim(TEXT("Rifle/AIM/MM_Rifle_Idle_ADS_AO_CC"));
	Animations.AimDown     = FindMannequinAnim(TEXT("Rifle/AIM/MM_Rifle_Idle_ADS_AO_CD"));
	Animations.Reload      = FindMannequinAnim(TEXT("Rifle/MM_Rifle_Reload"));
	Animations.Death       = FindMannequinAnim(TEXT("Death/MM_Death_Back_01"));

	USceneComponent* Root = GetCapsuleComponent();

	AimPivot = CreateDefaultSubobject<USceneComponent>(TEXT("AimPivot"));
	AimPivot->SetupAttachment(Root);
	AimPivot->SetRelativeLocation(FVector(0.f, 0.f, 35.f));
	GunMesh = IronMarch::CreateShape(this, TEXT("Gun"), EIronShape::Cube, AimPivot, FVector(35.f, 0.f, 0.f), FVector(0.7f, 0.1f, 0.12f));
	BarrelPartMesh   = IronMarch::CreateShape(this, TEXT("BarrelPart"),   EIronShape::Cube, AimPivot, FVector(80.f, 0.f, 0.f), FVector(0.3f, 0.08f, 0.08f));
	MagazinePartMesh = IronMarch::CreateShape(this, TEXT("MagazinePart"), EIronShape::Cube, AimPivot, FVector(35.f, 0.f, -15.f), FVector(0.12f, 0.06f, 0.25f));
	BarrelPartMesh->SetVisibility(false);
	MagazinePartMesh->SetVisibility(false);

	// --- Guns (the weapon component reshapes the gun meshes to match the equipped weapon) ---
	Weapon = CreateDefaultSubobject<UIronWeaponComponent>(TEXT("Weapon"));
	Weapon->SetVisuals(GunMesh, BarrelPartMesh, MagazinePartMesh);
}

void AKadeCharacter::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	CameraBoom->TargetArmLength = CameraDistance;
}

void AKadeCharacter::BeginPlay()
{
	Super::BeginPlay();

	Health->OnDeath.AddDynamic(this, &AKadeCharacter::HandleDeath);

	// Continue the run (after a death or a stage change), or start fresh.
	const UIronMarchGameInstance* GameInstance = GetGameInstance<UIronMarchGameInstance>();
	if (GameInstance && GameInstance->GetLoadout().bValid)
	{
		ApplyLoadout(GameInstance->GetLoadout());
	}
	else
	{
		FIronLoadout Fresh;
		Fresh.Grenades = StartingGrenades;
		Fresh.EquippedPrimary = StartingPrimary;
		if (StartingPrimary)
		{
			Fresh.UnlockedPrimaries.Add(StartingPrimary);
		}
		ApplyLoadout(Fresh);
	}
	if (!StartingPrimary && !Weapon->GetPrimary())
	{
		UE_LOG(LogTemp, Error, TEXT("%s has no StartingPrimary. Assign DA_Rifle in BP_Kade's class defaults."), *GetName());
	}
}

void AKadeCharacter::ApplyLoadout(const FIronLoadout& Loadout)
{
	Scrap = Loadout.Scrap;
	Grenades = Loadout.Grenades;
	UnlockedPrimaries = Loadout.UnlockedPrimaries;
	OwnedMods = Loadout.OwnedMods;
	Weapon->SetAllFittedMods(Loadout.FittedMods);
	Weapon->EquipPrimary(Loadout.EquippedPrimary ? Loadout.EquippedPrimary.Get() : StartingPrimary.Get());
}

FIronLoadout AKadeCharacter::MakeLoadout() const
{
	FIronLoadout Loadout;
	Loadout.bValid = true;
	Loadout.Scrap = Scrap;
	Loadout.Grenades = Grenades;
	Loadout.EquippedPrimary = Weapon->GetPrimary();
	Loadout.UnlockedPrimaries = UnlockedPrimaries;
	Loadout.OwnedMods = OwnedMods;
	Loadout.FittedMods = Weapon->GetAllFittedMods();
	return Loadout;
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
	if (InteractAction)
	{
		Input->BindAction(InteractAction, ETriggerEvent::Started, this, &AKadeCharacter::OnInteractPressed);
	}
}

// =============================================================================
// Input handlers - they only record what the player wants; Tick acts on it.
// While the workbench menu is open, buttons go to the menu instead (see UpdateWorkbenchMenu).
// =============================================================================

void AKadeCharacter::OnMove(const FInputActionValue& Value)     { MoveInput = Value.Get<FVector2D>(); }
void AKadeCharacter::OnAimStick(const FInputActionValue& Value) { AimStickInput = Value.Get<FVector2D>(); }
void AKadeCharacter::OnFireReleased()    { bWantsToFire = false; }
void AKadeCharacter::OnAimLockPressed()  { bAimLocked = true; }
void AKadeCharacter::OnAimLockReleased() { bAimLocked = false; }
void AKadeCharacter::OnReloadPressed()   { Weapon->StartReload(); }

void AKadeCharacter::OnFirePressed()
{
	if (AWorkbench* Bench = ActiveWorkbench.Get())
	{
		Bench->Confirm();
		return;
	}
	bWantsToFire = true;
}

void AKadeCharacter::OnInteractPressed()
{
	if (IsDead())
	{
		return;
	}
	if (AWorkbench* Bench = ActiveWorkbench.Get())
	{
		Bench->CloseMenu();
	}
	else if (AWorkbench* Nearby = NearbyWorkbench.Get())
	{
		Nearby->OpenMenu(this);
	}
}

void AKadeCharacter::OnJumpPressed()
{
	if (AWorkbench* Bench = ActiveWorkbench.Get())
	{
		Bench->Confirm();
		return;
	}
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
	if (AWorkbench* Bench = ActiveWorkbench.Get())
	{
		Bench->CloseMenu(); // crouch = "back" in the menu
		return;
	}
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
	if (IsDead() || ActiveWorkbench.IsValid() || Grenades <= 0 || GrenadeCooldown > 0.f || bThrowing)
	{
		return;
	}

	--Grenades;
	GrenadeCooldown = ThrowCooldown;

	// No throw clip set (BP_Kade Animations.Throw): throw instantly, as before.
	if (!Animations.Throw)
	{
		ReleaseGrenade();
		return;
	}

	// Play the throw on the upper body; the grenade leaves the hand ThrowWindup seconds from now (UpdateThrow).
	bThrowing = true;
	bGrenadeReleased = false;
	ThrowElapsed = 0.f;
	ThrowRate = (ThrowClipRelease - ThrowClipStart) / FMath::Max(ThrowWindup, 0.05f);
}

void AKadeCharacter::ReleaseGrenade()
{
	// Lob it upward along the aim, unless aiming down (then just drop it).
	FVector ThrowDirection = AimDirection;
	if (ThrowDirection.Z > -0.5f)
	{
		ThrowDirection = (ThrowDirection + FVector(0.f, 0.f, 0.6f)).GetSafeNormal();
	}
	// Add some of Kade's running speed so grenades don't feel slow when thrown on the move.
	const FVector Velocity = ThrowDirection * ThrowSpeed + FVector(GetVelocity().X * 0.5f, 0.f, 0.f);

	// From the throwing hand when there's a throw animation, otherwise from the gun.
	const FName ThrowHand = IronMarch::HandBone(this, true);
	const bool bFromHand = bThrowing && GetMesh()->DoesSocketExist(ThrowHand);
	const FVector Start = bFromHand ? GetMesh()->GetSocketLocation(ThrowHand) : GetMuzzleLocation();
	AIronGrenade::Throw(this, Start, Velocity, GrenadeClass);
}

void AKadeCharacter::UpdateThrow(float DeltaSeconds)
{
	if (!bThrowing)
	{
		return;
	}
	ThrowElapsed += DeltaSeconds;
	const float ClipTime = ThrowClipStart + ThrowElapsed * ThrowRate;
	if (!bGrenadeReleased && ClipTime >= ThrowClipRelease)
	{
		bGrenadeReleased = true;
		ReleaseGrenade();
	}
	if (ClipTime >= ThrowClipEnd)
	{
		bThrowing = false;
	}
}

void AKadeCharacter::GetThrowPose(float& OutClipTime, float& OutWeight) const
{
	OutClipTime = ThrowClipStart + ThrowElapsed * ThrowRate;
	OutWeight = 0.f;
	if (bThrowing)
	{
		const float In = FMath::Clamp(ThrowElapsed / KadeThrowFadeIn, 0.f, 1.f);
		const float Out = FMath::Clamp((ThrowClipEnd - OutClipTime) / (KadeThrowFadeOut * ThrowRate), 0.f, 1.f);
		OutWeight = In * Out;
	}
}

// =============================================================================
// Every frame
// =============================================================================

void AKadeCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (IsDead())
	{
		UpdateDeath(DeltaSeconds); // the death clip plays in UKadeAnimInstance, then the ragdoll takes over
		return;
	}

	UpdateCamera(DeltaSeconds);

	// At the workbench: stand still, the stick drives the menu.
	if (ActiveWorkbench.IsValid())
	{
		UpdateWorkbenchMenu();
		return;
	}

	// If crouch is held while in the air, crouch as soon as we land.
	if (bCrouchHeld && !bIsCrouched && GetCharacterMovement()->IsMovingOnGround())
	{
		Crouch();
	}

	UpdateAim();
	UpdateMovement();
	ApplyArenaLimits();
	UpdateBodyPose();
	UpdateThrow(DeltaSeconds);
	Weapon->UpdateFiring(DeltaSeconds, bWantsToFire && !bThrowing, GetMuzzleLocation(), AimDirection); // no shooting mid-throw
	GrenadeCooldown = FMath::Max(GrenadeCooldown - DeltaSeconds, 0.f);
}

void AKadeCharacter::UpdateAim()
{
	const AIronMarchPlayerController* PC = Cast<AIronMarchPlayerController>(GetController());
	FVector Desired = FVector::ZeroVector;

	bool bAnalogAim = false; // mouse and stick can aim at any angle; WASD only has 8 directions

	if (AimStickInput.Size() > 0.3f)
	{
		// 1) Right stick.
		Desired = FVector(AimStickInput.X, 0.f, AimStickInput.Y);
		bAnalogAim = true;
	}
	else if (PC && PC->IsUsingMouseAim())
	{
		// 2) Mouse cursor.
		PC->GetMouseAimDirection(AimPivot->GetComponentLocation(), Desired);
		bAnalogAim = true;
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
		// Free aim: point exactly where the player aims. Otherwise snap to the nearest of 8 directions.
		AimDirection = (bFreeAim && bAnalogAim) ? Desired.GetSafeNormal() : IronMarch::SnapToEightWay(Desired);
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
	// The mannequin animates itself (UKadeAnimInstance). Keep the gun in his right hand;
	// its rotation still comes from the aim direction, so shots always go exactly where you aim.
	USkeletalMeshComponent* Body = GetMesh();
	const FName GunHand = IronMarch::HandBone(this, true);
	const FName OffHand = IronMarch::HandBone(this, false); // holds the rifle while the right hand throws
	if (Body->DoesSocketExist(GunHand))
	{
		FVector GripLocation = Body->GetSocketLocation(GunHand);

		// While the right hand throws, the rifle moves to the left hand (blended, so it doesn't pop).
		float ClipTime = 0.f, ThrowWeight = 0.f;
		GetThrowPose(ClipTime, ThrowWeight);
		if (ThrowWeight > 0.f && Body->DoesSocketExist(OffHand))
		{
			GripLocation = FMath::Lerp(GripLocation, Body->GetSocketLocation(OffHand), ThrowWeight);
		}
		AimPivot->SetWorldLocation(GripLocation);
	}
}

void AKadeCharacter::UpdateCamera(float DeltaSeconds)
{
	// Slide the camera ahead of Kade in the direction he faces.
	CurrentLookAhead = FMath::FInterpTo(CurrentLookAhead, Facing * LookAheadDistance, DeltaSeconds, LookAheadSpeed);
	CameraBoom->TargetOffset = FVector(CurrentLookAhead, 0.f, 120.f);

	// Ease in and out of interiors.
	const float TargetDistance = CameraDistanceOverride > 0.f ? CameraDistanceOverride : CameraDistance;
	CameraBoom->TargetArmLength = FMath::FInterpTo(CameraBoom->TargetArmLength, TargetDistance, DeltaSeconds, CameraZoomSpeed);
}

// =============================================================================
// Workbench menu
// =============================================================================

void AKadeCharacter::SetNearbyWorkbench(AWorkbench* Bench) { NearbyWorkbench = Bench; }
AWorkbench* AKadeCharacter::GetNearbyWorkbench() const    { return NearbyWorkbench.Get(); }
AWorkbench* AKadeCharacter::GetActiveWorkbench() const    { return ActiveWorkbench.Get(); }

void AKadeCharacter::SetActiveWorkbench(AWorkbench* Bench)
{
	ActiveWorkbench = Bench;
	bWantsToFire = false;
	LastMenuInput = FIntPoint(1, 1); // ignore whatever the stick was doing when the menu opened
	if (Bench && bIsCrouched)
	{
		UnCrouch();
	}
}

void AKadeCharacter::UpdateWorkbenchMenu()
{
	// Turn the analogue stick / WASD into single steps: one step per push, not one per frame.
	const FIntPoint Input(
		FMath::Abs(MoveInput.X) > 0.5f ? static_cast<int32>(FMath::Sign(MoveInput.X)) : 0,
		FMath::Abs(MoveInput.Y) > 0.5f ? static_cast<int32>(FMath::Sign(MoveInput.Y)) : 0);

	AWorkbench* Bench = ActiveWorkbench.Get();
	if (Input.Y != 0 && Input.Y != LastMenuInput.Y)
	{
		Bench->MoveSelection(-Input.Y); // stick up = previous row
	}
	if (Input.X != 0 && Input.X != LastMenuInput.X)
	{
		Bench->Browse(Input.X);
	}
	LastMenuInput = Input;
}

// =============================================================================
// Scrap, grenades, guns
// =============================================================================

void AKadeCharacter::AddScrap(int32 Amount)
{
	Scrap += FMath::Max(Amount, 0);
}

bool AKadeCharacter::SpendScrap(int32 Amount)
{
	if (Amount > Scrap)
	{
		return false;
	}
	Scrap -= Amount;
	return true;
}

void AKadeCharacter::RefillGrenades()
{
	Grenades = FMath::Max(Grenades, StartingGrenades);
}

void AKadeCharacter::GiveHeavyWeapon(UIronWeaponData* HeavyWeapon)
{
	Weapon->GiveHeavy(HeavyWeapon);
	if (HeavyWeapon)
	{
		AIronMarchHUD::ShowToast(this, HeavyWeapon->DisplayName.ToString().ToUpper() + TEXT("!"), 1.5f);
	}
}

void AKadeCharacter::UnlockPrimary(UIronWeaponData* Primary)
{
	if (Primary)
	{
		UnlockedPrimaries.AddUnique(Primary);
	}
}

bool AKadeCharacter::OwnsMod(const UIronWeaponMod* Mod) const
{
	return Mod && OwnedMods.Contains(Mod);
}

void AKadeCharacter::AddOwnedMod(UIronWeaponMod* Mod)
{
	if (Mod)
	{
		OwnedMods.AddUnique(Mod);
	}
}

// =============================================================================
// Lock zones
// =============================================================================

void AKadeCharacter::SetArenaLimits(float MinX, float MaxX)
{
	bArenaLocked = true;
	ArenaMinX = MinX;
	ArenaMaxX = MaxX;
}

void AKadeCharacter::ClearArenaLimits()
{
	bArenaLocked = false;
}

void AKadeCharacter::ApplyArenaLimits()
{
	if (!bArenaLocked)
	{
		return;
	}
	// An invisible wall on both sides: push Kade back inside and kill his sideways speed.
	// Compare with < and > (not "clamped != X"): positions are doubles in UE5, and squeezing one into a
	// float changes it slightly, which made this fire every frame and kill Kade's speed inside the arena.
	FVector Location = GetActorLocation();
	if (Location.X >= ArenaMinX && Location.X <= ArenaMaxX)
	{
		return;
	}
	Location.X = FMath::Clamp<double>(Location.X, ArenaMinX, ArenaMaxX);
	SetActorLocation(Location);
	GetCharacterMovement()->Velocity.X = 0.f;
}

FVector AKadeCharacter::GetMuzzleLocation() const
{
	return AimPivot->GetComponentLocation() + AimDirection * Weapon->GetMuzzleLength();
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
	if (AWorkbench* Bench = ActiveWorkbench.Get())
	{
		Bench->CloseMenu();
	}
	Weapon->StopEverything();
	GunMesh->SetVisibility(false);
	BarrelPartMesh->SetVisibility(false);
	MagazinePartMesh->SetVisibility(false);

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

void AKadeCharacter::UpdateDeath(float DeltaSeconds)
{
	TimeSinceDeath += DeltaSeconds;

	// The clip ends with Kade mid-fall or just landed: hand the pose over to physics so he collapses for real.
	const UAnimSequence* Clip = Animations.Death;
	if (!bIsRagdoll && bRagdollAfterDeathClip && GetMesh()->GetPhysicsAsset()
		&& (!Clip || TimeSinceDeath >= Clip->GetPlayLength() - RagdollBeforeClipEnd))
	{
		StartRagdoll();
	}
}

void AKadeCharacter::StartRagdoll()
{
	USkeletalMeshComponent* Body = GetMesh();
	Body->SetCollisionProfileName(TEXT("Ragdoll"));                // the body was NoCollision while alive
	Body->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);     // don't snag on his own capsule or on enemies
	Body->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);   // don't push the camera around
	Body->SetAllBodiesSimulatePhysics(true);
	Body->SetSimulatePhysics(true);
	Body->WakeAllRigidBodies();

	// Ragdolls start at rest; a small downward nudge makes the fall flow on from the clip instead of pausing.
	Body->SetAllPhysicsLinearVelocity(FVector(0.f, 0.f, -150.f));
	bIsRagdoll = true;
}
