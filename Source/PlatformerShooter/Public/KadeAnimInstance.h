// Iron March - character animation (Kade and enemy soldiers), written in C++ (no Anim Blueprint graph).

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "KadeAnimInstance.generated.h"

class UAnimSequence;
class AKadeCharacter;

/**
 * The animation clips Kade uses. They live on AKadeCharacter (so BP_Kade's class defaults can swap them)
 * and default to the UE5 mannequin ("Manny") clips in /Game/Characters/Mannequins/Anims.
 */
USTRUCT(BlueprintType)
struct FKadeAnimSet
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Locomotion") TObjectPtr<UAnimSequence> Idle;
	UPROPERTY(EditAnywhere, Category = "Locomotion") TObjectPtr<UAnimSequence> JogForward;
	UPROPERTY(EditAnywhere, Category = "Locomotion") TObjectPtr<UAnimSequence> JogBackward; // running away from where he aims

	UPROPERTY(EditAnywhere, Category = "Jump") TObjectPtr<UAnimSequence> JumpStart;
	UPROPERTY(EditAnywhere, Category = "Jump") TObjectPtr<UAnimSequence> FallLoop;
	UPROPERTY(EditAnywhere, Category = "Jump") TObjectPtr<UAnimSequence> Land;

	/** Aim offset poses (mesh-space additive): gun pointing up, level and down. */
	UPROPERTY(EditAnywhere, Category = "Aim") TObjectPtr<UAnimSequence> AimUp;
	UPROPERTY(EditAnywhere, Category = "Aim") TObjectPtr<UAnimSequence> AimCenter;
	UPROPERTY(EditAnywhere, Category = "Aim") TObjectPtr<UAnimSequence> AimDown;

	/** Played on the upper body only, so Kade can reload while running. */
	UPROPERTY(EditAnywhere, Category = "Actions") TObjectPtr<UAnimSequence> Reload;
	UPROPERTY(EditAnywhere, Category = "Actions") TObjectPtr<UAnimSequence> Death;

	/** Grenade throw (Grenadier only). Which part plays, and how fast, comes from AGrenadierCharacter. */
	UPROPERTY(EditAnywhere, Category = "Actions") TObjectPtr<UAnimSequence> Throw;

	/** The UE5 mannequin's rifle clips. Only call from a constructor (it uses ConstructorHelpers). */
	static FKadeAnimSet LoadMannequinRifleSet();
};

/**
 * Does the actual pose work. Unreal splits an anim instance in two: the UObject (game thread) and a
 * "proxy" that may run on a worker thread. PreUpdate copies what we need from Kade (game thread);
 * Evaluate builds the pose from that copy.
 *
 * The pose is built in layers, like an Anim Blueprint would:
 *   1. Locomotion: idle blended with jog forward / jog backward by speed.
 *   2. Crouch: hips lowered, legs bent with two-bone IK so the feet stay planted.
 *   3. Air: jump start / fall loop, and a short landing dip.
 *   4. Reload: upper body (spine and up) only.
 *   5. Throw (Grenadier): full body, faded in and out.
 *   6. Aim offset: tilts the arms and spine to point the rifle up or down.
 *   Death replaces everything.
 */
struct FKadeAnimProxy : public FAnimInstanceProxy
{
	FKadeAnimProxy() = default;
	explicit FKadeAnimProxy(UAnimInstance* Instance) : FAnimInstanceProxy(Instance) {}

	virtual void PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds) override;
	virtual bool Evaluate(FPoseContext& Output) override;

private:
	/** Reads one clip at a time into Out (handles looping and root-motion lock). */
	static void Sample(const UAnimSequence* Anim, float Time, bool bLoop, FPoseContext& Out);

	/** Out = lerp(Out, Other, Weight), only for bones where Mask is true (or all bones if Mask is empty). */
	static void BlendInto(FPoseContext& Out, const FPoseContext& Other, float Weight, const TArray<bool>& Mask = {});

	void ApplyCrouch(FPoseContext& Output) const;
	void ApplyAimOffset(FPoseContext& Output) const;
	TArray<bool> MakeUpperBodyMask(const FPoseContext& Pose) const;

	// Copied from Kade each frame.
	FKadeAnimSet Anims;
	bool bDead = false;

	// Playback clocks (seconds into each clip).
	float IdleTime = 0.f;
	float JogForwardTime = 0.f;
	float JogBackwardTime = 0.f;
	float AirTime = 0.f;
	float LandTime = 100.f;
	float ReloadTime = 0.f;
	float DeathTime = 0.f;
	float ThrowTime = 0.f;      // seconds into the throw clip (set by the Grenadier)
	float DeathPlayRate = 1.f;  // enemies randomise it a little

	// Blend weights, smoothed so nothing pops.
	float JogForwardWeight = 0.f;
	float JogBackwardWeight = 0.f;
	float AirWeight = 0.f;
	float RisingWeight = 0.f;   // within the air layer: 1 = jump start, 0 = fall loop
	float CrouchWeight = 0.f;
	float ReloadWeight = 0.f;
	float ThrowWeight = 0.f;
	float AimPitch = 0.f;       // -1 = straight down, +1 = straight up

	bool bWasInAir = false;
};

/** Set as the mesh AnimClass of Kade and of the Conscripts (and their subclasses). All logic is in FKadeAnimProxy above. */
UCLASS(Transient, NotBlueprintable)
class PLATFORMERSHOOTER_API UKadeAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override { return new FKadeAnimProxy(this); }
};
