// Iron March - Grenadier.

#include "GrenadierCharacter.h"

#include "Animation/AnimSequence.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "HealthComponent.h"
#include "IronGrenade.h"
#include "IronMarchTypes.h"
#include "IronProjectile.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	// Names are unique to this file: unity builds merge .cpp files, and ConscriptCharacter.cpp has its own.
	const FLinearColor GrenadierWarningRed(1.f, 0.f, 0.f);

	// How quickly the throw clip fades in at the start and out at the end (seconds).
	constexpr float ThrowFadeIn = 0.15f;
	constexpr float ThrowFadeOut = 0.25f;
}

AGrenadierCharacter::AGrenadierCharacter()
{
	// Looks: same soldier, darker uniform and an orange beret.
	UniformColor = FLinearColor(0.18f, 0.2f, 0.08f);
	BeretColor = FLinearColor(0.8f, 0.35f, 0.02f);

	// Fights from further back with one slow, readable throw.
	PreferredRangeMin = 700.f;
	PreferredRangeMax = 1050.f;
	FireRange = 1200.f;
	WarnTime = 0.75f; // the grenade wind-up
	BurstCount = 1;   // one grenade per throw
	CooldownMin = 2.2f;
	CooldownMax = 3.2f;
	bCanFireLow = false;
	ScrapValue = 15;
	BulletDamage = 4.f; // his rifle is weaker than a Conscript's (6): the grenade is the real threat

	Health->MaxHealth = 80.f; // one more rifle hit than a Conscript

	// The throw clip (Animations.Throw) is set in BP_Grenadier, not loaded here: retargeted clips can't be
	// loaded this early (while the editor starts up), they come back as a T-pose.

	// Held in the right hand while winding up; hidden until the warning starts. Placed in OnConstruction.
	HeldGrenade = IronMarch::CreateShape(this, TEXT("HeldGrenade"), EIronShape::Sphere, GetMesh(), HeldGrenadeOffset, FVector(HeldGrenadeSize));
	HeldGrenade->SetupAttachment(GetMesh(), TEXT("hand_r"));
	HeldGrenade->SetVisibility(false);

	GrenadeClass = AIronGrenade::StaticClass();
}

void AGrenadierCharacter::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform); // sets up the rifle

	// Set here rather than only in the constructor, so an old value saved in a Blueprint or level can't
	// leave the grenade off his hand.
	HeldGrenade->AttachToComponent(GetMesh(), FAttachmentTransformRules::KeepRelativeTransform, IronMarch::HandBone(this, true));
	HeldGrenade->SetRelativeLocation(HeldGrenadeOffset);
	HeldGrenade->SetRelativeScale3D(FVector(HeldGrenadeSize));
	HeldGrenade->SetVisibility(bTelegraphOn && IsGrenadeTurn());

	IronMarch::Paint(HeldGrenade, GrenadierWarningRed);
}

void AGrenadierCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds); // puts the gun in the right hand

	// Facing left he's drawn mirrored, so his throwing hand is the other hand bone: keep the grenade on it.
	const FName ThrowHand = IronMarch::HandBone(this, true);
	if (HeldGrenade->GetAttachSocketName() != ThrowHand)
	{
		HeldGrenade->AttachToComponent(GetMesh(), FAttachmentTransformRules::KeepRelativeTransform, ThrowHand);
	}

	if (!bThrowPlaying || IsDead())
	{
		return;
	}

	ThrowElapsed += DeltaSeconds;
	float ClipTime = 0.f;
	float Weight = 0.f;
	GetThrowPose(ClipTime, Weight);
	if (ClipTime >= ThrowClipEnd)
	{
		bThrowPlaying = false;
		return;
	}

	// The right hand is busy with the grenade, so the rifle moves to the left hand (which stays forward in the clip).
	USkeletalMeshComponent* Body = GetMesh();
	const FName RightHand = IronMarch::HandBone(this, true);
	const FName LeftHand = IronMarch::HandBone(this, false);
	if (Body->DoesSocketExist(RightHand) && Body->DoesSocketExist(LeftHand))
	{
		const FVector Right = Body->GetSocketLocation(RightHand);
		const FVector Left = Body->GetSocketLocation(LeftHand);
		AimPivot->SetWorldLocation(FMath::Lerp(Right, Left, Weight));
	}
}

void AGrenadierCharacter::GetThrowPose(float& OutClipTime, float& OutWeight) const
{
	OutClipTime = ThrowClipStart + ThrowElapsed * ThrowRate;
	OutWeight = 0.f;
	if (!bThrowPlaying)
	{
		return;
	}
	const float In = FMath::Clamp(ThrowElapsed / ThrowFadeIn, 0.f, 1.f);
	const float Out = FMath::Clamp((ThrowClipEnd - OutClipTime) / (ThrowFadeOut * ThrowRate), 0.f, 1.f);
	OutWeight = In * Out;
}

// =============================================================================
// Attack pattern: grenade, pause, rifle burst, cooldown, grenade...
// =============================================================================

float AGrenadierCharacter::GetWarnTime() const
{
	return IsGrenadeTurn() ? WarnTime : RifleWarnTime;
}

int32 AGrenadierCharacter::GetBurstCount() const
{
	return IsGrenadeTurn() ? 1 : RifleBurstCount;
}

float AGrenadierCharacter::GetShotInterval() const
{
	return IsGrenadeTurn() ? ShotInterval : RifleShotInterval;
}

float AGrenadierCharacter::GetCooldownTime() const
{
	// Short pause between the grenade and the rifle; the full cooldown before the next grenade.
	const bool bRifleNext = bLastAttackWasGrenade && !IsGrenadeTurn();
	return bRifleNext ? PauseAfterThrow : Super::GetCooldownTime();
}

void AGrenadierCharacter::OnAttackFinished()
{
	bLastAttackWasGrenade = IsGrenadeTurn();
	bGrenadeTurn = !bLastAttackWasGrenade; // alternate (IsGrenadeTurn() still forces grenades if the burst is 0)
}

void AGrenadierCharacter::SetTelegraph(bool bOn)
{
	// Not calling Super: it paints the gun for every warning, but here only the rifle warning should.
	bTelegraphOn = bOn;

	if (IsGrenadeTurn())
	{
		// Grenade warning: the glowing grenade in his hand, and the wind-up.
		HeldGrenade->SetVisibility(bOn);
		SetGunWarning(false);
		if (bOn && !bThrowPlaying)
		{
			bThrowPlaying = Animations.Throw != nullptr;
			ThrowElapsed = 0.f;
			// Speed the clip up so the release frame lands exactly when the warning ends and the grenade spawns.
			ThrowRate = (ThrowClipRelease - ThrowClipStart) / FMath::Max(GetWarnTime(), 0.1f);
		}
	}
	else
	{
		// Rifle warning: the gun glows red, like a Conscript's.
		HeldGrenade->SetVisibility(false);
		SetGunWarning(bOn);
	}
}

void AGrenadierCharacter::FireShot()
{
	const APawn* Target = UGameplayStatics::GetPlayerPawn(this, 0);
	if (IsDead() || !Target)
	{
		return;
	}

	if (!IsGrenadeTurn())
	{
		// Rifle: a Conscript bullet, with some random spread up or down.
		const float SpreadDegrees = FMath::FRandRange(-RifleSpreadDegrees, RifleSpreadDegrees);
		const FVector Direction = GetAimDirection().RotateAngleAxis(SpreadDegrees, FVector(0.f, 1.f, 0.f)); // Y = the screen's depth axis
		AIronProjectile::Fire(this, GetMuzzleLocation(), Direction, BulletDamage, BulletSpeed, BulletSize, FLinearColor(1.f, 0.25f, 0.f), ProjectileClass);
		IronMarch::SpawnMuzzleFlash(this, MuzzleFlash, GetMuzzleLocation(), Direction, MuzzleFlashScale);
		return;
	}

	// Grenade: from his hand to Kade's feet. The engine works out the launch velocity for that arc.
	const FVector Start = HeldGrenade->GetComponentLocation();
	const FVector End = Target->GetActorLocation() - FVector(0.f, 0.f, 80.f);
	const float Gravity = GetWorld()->GetGravityZ() * AIronGrenade::GravityScale;

	FVector Velocity;
	if (!UGameplayStatics::SuggestProjectileVelocity_CustomArc(this, Velocity, Start, End, Gravity, ThrowArc))
	{
		return;
	}

	if (AIronGrenade* Grenade = AIronGrenade::Throw(this, Start, Velocity, GrenadeClass))
	{
		Grenade->Configure(GrenadeDamage, GrenadeRadius, GrenadeFuse, FLinearColor(0.8f, 0.1f, 0.02f));
	}
}
