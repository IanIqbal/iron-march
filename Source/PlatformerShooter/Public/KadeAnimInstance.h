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
 *   1. Locomotion: idle blended with jog forward / jog backward by speed. While moving, the arms keep
 *      the idle clip's aiming pose (the jog clips swing them), so the rifle stays held firmly.
 *   2. Crouch: hips lowered, legs bent with two-bone IK so the feet stay planted.
 *   3. Air: jump start / fall loop, and a short landing dip.
 *   4. Reload: arms only, added on top as motion (how the clip moves away from its first frame), so the
 *      shoulders and torso stay where the locomotion has them.
 *   5. Throw: upper body for Kade (he can throw on the run), full body for the Grenadier.
 *   6. Aim offset: tilts the arms and spine to point the rifle up or down.
 *   7. Turn toward the camera while running or jumping (those clips hold the torso square to the side): partly at the hips, the
 *      rest at the waist; the head keeps looking ahead.
 *   8. Mirror when facing left. The rifle clips are right-handed, so a plain 180-degree turn would show the
 *      camera his back; mirrored, facing left looks exactly like facing right flipped.
 *   Death replaces layers 1-7 (and is mirrored too).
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

	/** Turns the body toward the camera by Degrees: HipShare of it at the hips, the rest at the waist.
	 *  The head turns back to look ahead. */
	static void ApplyRunTurn(FPoseContext& Output, float Degrees, float HipShare);

	/** Flips the pose left/right (across the mesh's sideways X axis), swapping left and right bones. */
	void ApplyMirror(FPoseContext& Output);

	/** For each bone, the compact index of its left/right partner (itself if it has none). Built from bone names. */
	TArray<int32> MirrorPartner;
	TArray<bool> MakeUpperBodyMask(const FPoseContext& Pose) const;

	/** True for the given bones and everything below them in the hierarchy. */
	static TArray<bool> MakeMask(const FPoseContext& Pose, std::initializer_list<FName> Roots);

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
	bool bThrowUpperBodyOnly = false;
	bool bMirror = false;          // facing left
	float RunTurnDegrees = 0.f;    // toward the camera while running
	float RunTurnHipShare = 0.f;   // how much of it the hips do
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
