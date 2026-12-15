// Iron March - character animation (Kade and enemy soldiers), written in C++ (no Anim Blueprint graph).

#include "KadeAnimInstance.h"

#include "Animation/AnimSequence.h"
#include "Animation/AnimationPoseData.h"
#include "AnimationRuntime.h"
#include "BonePose.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "IronWeaponComponent.h"
#include "ConscriptCharacter.h"
#include "GrenadierCharacter.h"
#include "KadeCharacter.h"
#include "UObject/ConstructorHelpers.h"
#include "TwoBoneIK.h"

namespace
{
	// How quickly each layer fades in/out (higher = snappier). Run-and-gun wants fast.
	constexpr float LocomotionBlendSpeed = 12.f;
	constexpr float AirBlendSpeed = 14.f;
	constexpr float CrouchBlendSpeed = 14.f;
	constexpr float ReloadBlendSpeed = 10.f;
	constexpr float AimBlendSpeed = 16.f;

	// The rifle jog clips cover about this many cm per second; play rate scales from this.
	constexpr float JogClipSpeed = 610.f;

	// Crouch: how far the hips drop (cm). The legs bend with IK to keep the feet where they were.
	constexpr float CrouchHipDrop = 42.f;

	// UE5 mannequin bone names.
	const FName PelvisBone(TEXT("pelvis"));
	const FName UpperBodyRootBone(TEXT("spine_01"));
	const FName LeftArmRootBone(TEXT("clavicle_l"));
	const FName RightArmRootBone(TEXT("clavicle_r"));
	const FName HeadBone(TEXT("head"));
	const FName LegBones[2][3] = {
		{ TEXT("thigh_l"), TEXT("calf_l"), TEXT("foot_l") },
		{ TEXT("thigh_r"), TEXT("calf_r"), TEXT("foot_r") },
	};

	float WrapTime(float Time, const UAnimSequence* Anim)
	{
		const float Length = Anim ? Anim->GetPlayLength() : 0.f;
		return Length > 0.f ? FMath::Fmod(Time, Length) : 0.f;
	}

	FCompactPoseBoneIndex FindBone(const FBoneContainer& Bones, FName Name)
	{
		const int32 MeshIndex = Bones.GetPoseBoneIndexForBoneName(Name);
		return MeshIndex == INDEX_NONE ? FCompactPoseBoneIndex(INDEX_NONE) : Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(MeshIndex));
	}
}

// =============================================================================
// Default clips
// =============================================================================

FKadeAnimSet FKadeAnimSet::LoadMannequinRifleSet()
{
	auto Find = [](const TCHAR* RelativePath) -> UAnimSequence*
	{
		const FString Path = FString(TEXT("/Game/Characters/Mannequins/Anims/")) + RelativePath;
		ConstructorHelpers::FObjectFinder<UAnimSequence> Finder(*(Path + TEXT(".") + FPaths::GetBaseFilename(Path)));
		return Finder.Object;
	};
	FKadeAnimSet Set;
	Set.Idle        = Find(TEXT("Rifle/MF_Rifle_Idle_ADS"));
	Set.JogForward  = Find(TEXT("Rifle/Jog/MF_Rifle_Jog_Fwd"));
	Set.JogBackward = Find(TEXT("Rifle/Jog/MF_Rifle_Jog_Bwd"));
	Set.JumpStart   = Find(TEXT("Rifle/Jump/MM_Rifle_Jump_Start"));
	Set.FallLoop    = Find(TEXT("Rifle/Jump/MM_Rifle_Jump_Fall_Loop"));
	Set.Land        = Find(TEXT("Rifle/Jump/MM_Rifle_Jump_Fall_Land"));
	Set.AimUp       = Find(TEXT("Rifle/AIM/MM_Rifle_Idle_ADS_AO_CU"));
	Set.AimCenter   = Find(TEXT("Rifle/AIM/MM_Rifle_Idle_ADS_AO_CC"));
	Set.AimDown     = Find(TEXT("Rifle/AIM/MM_Rifle_Idle_ADS_AO_CD"));
	Set.Reload      = Find(TEXT("Rifle/MM_Rifle_Reload"));
	Set.Death       = Find(TEXT("Death/MM_Death_Back_01"));
	return Set;
}

// =============================================================================
// Game thread: copy the character's state and advance clocks
// =============================================================================

void FKadeAnimProxy::PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds)
{
	FAnimInstanceProxy::PreUpdate(InAnimInstance, DeltaSeconds);

	// The same animation drives Kade and the enemy soldiers: read what we need from whichever owns the mesh.
	const ACharacter* Character = Cast<ACharacter>(InAnimInstance->TryGetPawnOwner());
	bool bIsDeadNow = false;
	bool bReloading = false;
	FVector AimDirection = FVector::ForwardVector;
	if (const AKadeCharacter* Kade = Cast<AKadeCharacter>(Character))
	{
		Anims = Kade->GetAnimations();
		bIsDeadNow = Kade->IsDead();
		bReloading = Kade->GetWeapon() && Kade->GetWeapon()->IsReloading();
		AimDirection = Kade->GetAimDirection();
		Kade->GetThrowPose(ThrowTime, ThrowWeight);
		RunTurnDegrees = Kade->RunTurnTowardCamera;
		RunTurnHipShare = Kade->RunTurnHipShare;
		bThrowUpperBodyOnly = true; // Kade keeps running and jumping while he throws
	}
	else if (const AConscriptCharacter* Soldier = Cast<AConscriptCharacter>(Character))
	{
		Anims = Soldier->GetAnimations();
		bIsDeadNow = Soldier->IsDead();
		AimDirection = Soldier->GetAimDirection(); // enemies never reload on screen
		DeathPlayRate = Soldier->GetDeathPlayRate();
		RunTurnDegrees = Soldier->RunTurnTowardCamera;
		RunTurnHipShare = Soldier->RunTurnHipShare;

		// The Grenadier runs its own throw clock, so the release frame lines up with the grenade spawning.
		ThrowWeight = 0.f;
		if (const AGrenadierCharacter* Grenadier = Cast<AGrenadierCharacter>(Soldier))
		{
			Grenadier->GetThrowPose(ThrowTime, ThrowWeight);
		}
		bThrowUpperBodyOnly = false; // the Grenadier stands still to throw
	}
	else
	{
		return; // e.g. the mesh shown in the Blueprint editor viewport
	}

	const float Dt = DeltaSeconds;

	// Facing left = drawn mirrored (see the class comment). Same test as IronMarch::HandBone.
	bMirror = Character->GetActorForwardVector().X < 0.f;

	// --- Death: freeze everything else and play the fall once ---
	if (bIsDeadNow)
	{
		if (!bDead)
		{
			DeathTime = 0.f;
		}
		bDead = true;
		DeathTime += Dt * DeathPlayRate;
		return;
	}
	bDead = false;

	const UCharacterMovementComponent* Move = Character->GetCharacterMovement();
	const FVector Velocity = Character->GetVelocity();
	const bool bInAir = Move && Move->IsFalling();

	// --- Ground locomotion ---
	// Kade always faces his aim, so running the other way means jogging backwards.
	const float Facing = Character->GetActorForwardVector().X >= 0.f ? 1.f : -1.f;
	// Normally everyone moves only along X. The exception is an enemy marching out of a barracks
	// toward the camera (off the play plane): then his speed along Y is "forward".
	const bool bWalkingTowardCamera = FMath::Abs(Velocity.Y) > FMath::Abs(Velocity.X);
	const float ForwardSpeed = bWalkingTowardCamera ? Velocity.Size2D() : Velocity.X * Facing; // + = toward the way he faces
	const float SpeedAlpha = FMath::Clamp(FMath::Abs(ForwardSpeed) / 300.f, 0.f, 1.f); // full jog from 300 cm/s
	const bool bGrounded = !bInAir;
	const float TargetForward  = (bGrounded && ForwardSpeed > 10.f)  ? SpeedAlpha : 0.f;
	const float TargetBackward = (bGrounded && ForwardSpeed < -10.f) ? SpeedAlpha : 0.f;
	JogForwardWeight  = FMath::FInterpTo(JogForwardWeight,  TargetForward,  Dt, LocomotionBlendSpeed);
	JogBackwardWeight = FMath::FInterpTo(JogBackwardWeight, TargetBackward, Dt, LocomotionBlendSpeed);

	// Feet speed matches ground speed so they don't slide.
	const float PlayRate = FMath::Clamp(FMath::Abs(ForwardSpeed) / JogClipSpeed, 0.5f, 1.5f);
	IdleTime += Dt;
	JogForwardTime += Dt * PlayRate;
	JogBackwardTime += Dt * PlayRate;

	// --- Air ---
	if (bInAir && !bWasInAir)
	{
		AirTime = 0.f; // just left the ground
	}
	if (!bInAir && bWasInAir)
	{
		LandTime = 0.f; // just touched down
	}
	bWasInAir = bInAir;
	AirTime += Dt;
	LandTime += Dt;
	AirWeight    = FMath::FInterpTo(AirWeight,    bInAir ? 1.f : 0.f, Dt, AirBlendSpeed);
	RisingWeight = FMath::FInterpTo(RisingWeight, Velocity.Z > 150.f ? 1.f : 0.f, Dt, AirBlendSpeed * 0.5f);

	// --- Crouch ---
	CrouchWeight = FMath::FInterpTo(CrouchWeight, Character->bIsCrouched ? 1.f : 0.f, Dt, CrouchBlendSpeed);

	// --- Reload (restart the clip each time a reload begins) ---
	if (bReloading && ReloadWeight <= KINDA_SMALL_NUMBER)
	{
		ReloadTime = 0.f;
	}
	ReloadTime += Dt;
	ReloadWeight = FMath::FInterpTo(ReloadWeight, bReloading ? 1.f : 0.f, Dt, ReloadBlendSpeed);

	// --- Aim: 0 = level, +1 = straight up, -1 = straight down (45 degrees = 0.5) ---
	const float AimAngle = FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(AimDirection.Z, -1.f, 1.f)));
	AimPitch = FMath::FInterpTo(AimPitch, AimAngle / 90.f, Dt, AimBlendSpeed);
}

// =============================================================================
// Worker thread: build the pose
// =============================================================================

bool FKadeAnimProxy::Evaluate(FPoseContext& Output)
{
	if (!Anims.Idle)
	{
		Output.ResetToRefPose();
		return true;
	}

	if (bDead && Anims.Death)
	{
		Sample(Anims.Death, DeathTime, false, Output);
		if (bMirror)
		{
			ApplyMirror(Output);
		}
		return true;
	}

	// 1. Locomotion: start from idle, mix in the jogs.
	Sample(Anims.Idle, IdleTime, true, Output);
	if (Anims.JogForward && JogForwardWeight > KINDA_SMALL_NUMBER)
	{
		FPoseContext Jog(Output);
		Sample(Anims.JogForward, JogForwardTime, true, Jog);
		BlendInto(Output, Jog, JogForwardWeight);
	}
	if (Anims.JogBackward && JogBackwardWeight > KINDA_SMALL_NUMBER)
	{
		FPoseContext Jog(Output);
		Sample(Anims.JogBackward, JogBackwardTime, true, Jog);
		BlendInto(Output, Jog, JogBackwardWeight);
	}

	// Firm grip: the jog clips swing the arms, so while moving, take the arms (from the collarbones down) from
	// the idle clip's aiming pose. The torso still bobs with the jog and carries the arms with it.
	const float MovingWeight = FMath::Clamp(JogForwardWeight + JogBackwardWeight, 0.f, 1.f);
	if (MovingWeight > KINDA_SMALL_NUMBER)
	{
		FPoseContext Hold(Output);
		Sample(Anims.Idle, IdleTime, true, Hold);
		BlendInto(Output, Hold, MovingWeight, MakeMask(Output, { LeftArmRootBone, RightArmRootBone }));
	}

	// 2. Crouch (there's no crouch clip in the mannequin pack, so it's made procedurally).
	if (CrouchWeight > KINDA_SMALL_NUMBER)
	{
		ApplyCrouch(Output);
	}

	// 3. Air: fall loop, with the jump start on top while still rising.
	if (Anims.FallLoop && AirWeight > KINDA_SMALL_NUMBER)
	{
		FPoseContext Air(Output);
		Sample(Anims.FallLoop, AirTime, true, Air);
		if (Anims.JumpStart && RisingWeight > KINDA_SMALL_NUMBER)
		{
			FPoseContext Rise(Output);
			Sample(Anims.JumpStart, AirTime, false, Rise);
			BlendInto(Air, Rise, RisingWeight);
		}
		BlendInto(Output, Air, AirWeight);
	}

	// Landing dip: fades out over the clip, and is skipped if Kade lands running.
	if (Anims.Land && LandTime < Anims.Land->GetPlayLength())
	{
		const float Fade = 1.f - LandTime / Anims.Land->GetPlayLength();
		const float Running = FMath::Clamp(JogForwardWeight + JogBackwardWeight, 0.f, 1.f);
		const float Weight = Fade * (1.f - Running) * (1.f - CrouchWeight);
		if (Weight > KINDA_SMALL_NUMBER)
		{
			FPoseContext Land(Output);
			Sample(Anims.Land, LandTime, false, Land);
			BlendInto(Output, Land, Weight);
		}
	}

	// 4. Reload on the arms only, as added motion. Copying the clip's arms outright pulled the shoulders back
	// (the clip was made for a torso turned ~30 degrees toward the camera). Instead, take how each arm bone
	// moves away from the clip's first frame and add that to the arm as it is now.
	if (Anims.Reload && ReloadWeight > KINDA_SMALL_NUMBER)
	{
		FPoseContext Reload(Output);
		FPoseContext ReloadStart(Output);
		Sample(Anims.Reload, ReloadTime, false, Reload);
		Sample(Anims.Reload, 0.f, false, ReloadStart);
		const TArray<bool> Arms = MakeMask(Output, { LeftArmRootBone, RightArmRootBone });
		for (const FCompactPoseBoneIndex Bone : Output.Pose.ForEachBoneIndex())
		{
			if (!Arms[Bone.GetInt()])
			{
				continue;
			}
			const FTransform& Now = Reload.Pose[Bone];
			const FTransform& Start = ReloadStart.Pose[Bone];
			const FQuat DeltaRotation = FQuat::Slerp(FQuat::Identity, Now.GetRotation() * Start.GetRotation().Inverse(), ReloadWeight);
			FTransform& Target = Output.Pose[Bone];
			Target.SetRotation((DeltaRotation * Target.GetRotation()).GetNormalized());
			Target.AddToTranslation((Now.GetTranslation() - Start.GetTranslation()) * ReloadWeight);
		}
	}

	// 5. Grenade throw.
	if (Anims.Throw && ThrowWeight > KINDA_SMALL_NUMBER)
	{
		FPoseContext Throw(Output);
		Sample(Anims.Throw, ThrowTime, false, Throw);
		BlendInto(Output, Throw, ThrowWeight, bThrowUpperBodyOnly ? MakeUpperBodyMask(Output) : TArray<bool>());
	}

	// 6. Point the rifle up/down.
	ApplyAimOffset(Output);

	// 7. Turn toward the camera while running or in the air: the jog and jump clips both hold the chest square
	// to the side (the idle stance is already open to the camera, so it needs no turn).
	const float TurnWeight = FMath::Max(MovingWeight, AirWeight);
	if (RunTurnDegrees != 0.f && TurnWeight > KINDA_SMALL_NUMBER)
	{
		ApplyRunTurn(Output, RunTurnDegrees * TurnWeight, RunTurnHipShare);
	}

	// 8. Facing left: mirror.
	if (bMirror)
	{
		ApplyMirror(Output);
	}
	return true;
}

namespace
{
	/** "thigh_l" -> "thigh_r", "LeftArm" -> "RightArm"; names without a side come back unchanged. */
	FString MirrorBoneName(const FString& Name)
	{
		if (Name.EndsWith(TEXT("_l"))) { return Name.LeftChop(2) + TEXT("_r"); }
		if (Name.EndsWith(TEXT("_r"))) { return Name.LeftChop(2) + TEXT("_l"); }
		if (Name.EndsWith(TEXT("_L"))) { return Name.LeftChop(2) + TEXT("_R"); }
		if (Name.EndsWith(TEXT("_R"))) { return Name.LeftChop(2) + TEXT("_L"); }
		if (Name.Contains(TEXT("Left")))  { return Name.Replace(TEXT("Left"), TEXT("Right")); }
		if (Name.Contains(TEXT("Right"))) { return Name.Replace(TEXT("Right"), TEXT("Left")); }
		return Name;
	}

	/** Reflects a rotation across the plane X = 0 (the mesh's sideways axis). */
	FQuat MirrorAcrossX(const FQuat& Q)
	{
		return FQuat(Q.X, -Q.Y, -Q.Z, Q.W);
	}
}

void FKadeAnimProxy::ApplyRunTurn(FPoseContext& Output, float Degrees, float HipShare)
{
	const FBoneContainer& Bones = Output.Pose.GetBoneContainer();
	const FCompactPoseBoneIndex Hips = FindBone(Bones, PelvisBone);
	const FCompactPoseBoneIndex Waist = FindBone(Bones, UpperBodyRootBone);
	const FCompactPoseBoneIndex Head = FindBone(Bones, HeadBone);
	if (!Hips.IsValid() || !Waist.IsValid())
	{
		return;
	}

	FCSPose<FCompactPose> Pose;
	Pose.InitPose(Output.Pose);
	const FQuat HeadBefore = Head.IsValid() ? Pose.GetComponentSpaceTransform(Head).GetRotation() : FQuat::Identity;

	// Turns a bone about the mesh's up axis, pivoting on the bone itself (its children follow).
	auto TurnBone = [&Pose](FCompactPoseBoneIndex Bone, float TurnDegrees)
	{
		FTransform Transform = Pose.GetComponentSpaceTransform(Bone);
		Transform.SetRotation(FQuat(FVector::UpVector, FMath::DegreesToRadians(TurnDegrees)) * Transform.GetRotation());
		TArray<FBoneTransform> Changed = { FBoneTransform(Bone, Transform) };
		Pose.SafeSetCSBoneTransforms(Changed);
	};

	// Hips first (the legs and everything above follow), then the waist twists the rest of the way.
	const float HipDegrees = Degrees * FMath::Clamp(HipShare, 0.f, 1.f);
	TurnBone(Hips, HipDegrees);
	TurnBone(Waist, Degrees - HipDegrees);
	TArray<FBoneTransform> Changed;

	// The head goes along with the shoulders but keeps its old facing, so he still looks where he runs.
	if (Head.IsValid())
	{
		FTransform HeadTransform = Pose.GetComponentSpaceTransform(Head);
		HeadTransform.SetRotation(HeadBefore);
		Changed = { FBoneTransform(Head, HeadTransform) };
		Pose.SafeSetCSBoneTransforms(Changed);
	}
	FCSPose<FCompactPose>::ConvertComponentPosesToLocalPoses(MoveTemp(Pose), Output.Pose);
}

void FKadeAnimProxy::ApplyMirror(FPoseContext& Output)
{
	FCompactPose& Pose = Output.Pose;
	const FBoneContainer& Bones = Pose.GetBoneContainer();
	const int32 NumBones = Pose.GetNumBones();

	// Pair up left/right bones by name (once per skeleton/LOD), so any humanoid skeleton works.
	if (MirrorPartner.Num() != NumBones)
	{
		const FReferenceSkeleton& RefSkeleton = Bones.GetReferenceSkeleton();
		TMap<FName, int32> IndexByName;
		for (const FCompactPoseBoneIndex Bone : Pose.ForEachBoneIndex())
		{
			IndexByName.Add(RefSkeleton.GetBoneName(Bones.MakeMeshPoseIndex(Bone).GetInt()), Bone.GetInt());
		}
		MirrorPartner.SetNum(NumBones);
		for (const FCompactPoseBoneIndex Bone : Pose.ForEachBoneIndex())
		{
			const FName Name = RefSkeleton.GetBoneName(Bones.MakeMeshPoseIndex(Bone).GetInt());
			const int32* Partner = IndexByName.Find(FName(*MirrorBoneName(Name.ToString())));
			MirrorPartner[Bone.GetInt()] = Partner ? *Partner : Bone.GetInt();
		}
	}

	// Work in component (mesh) space: current pose and reference pose.
	FCSPose<FCompactPose> Current;
	Current.InitPose(Pose);
	FCompactPose RefPose;
	RefPose.SetBoneContainer(&Bones);
	RefPose.ResetToRefPose();
	FCSPose<FCompactPose> Reference;
	Reference.InitPose(RefPose);

	// Each bone takes its partner's transform reflected across X. Left and right bones have mirrored axes, so the
	// rotation is corrected by how the two bones differ in the reference pose.
	TArray<FTransform> Mirrored;
	Mirrored.SetNum(NumBones);
	for (const FCompactPoseBoneIndex Bone : Pose.ForEachBoneIndex())
	{
		const FCompactPoseBoneIndex Partner(MirrorPartner[Bone.GetInt()]);
		const FTransform& Source = Current.GetComponentSpaceTransform(Partner);
		const FQuat RefSource = Reference.GetComponentSpaceTransform(Partner).GetRotation();
		const FQuat RefTarget = Reference.GetComponentSpaceTransform(Bone).GetRotation();

		const FQuat Rotation = MirrorAcrossX(Source.GetRotation()) * (MirrorAcrossX(RefSource).Inverse() * RefTarget);
		FVector Location = Source.GetTranslation();
		Location.X = -Location.X;
		Mirrored[Bone.GetInt()] = FTransform(Rotation.GetNormalized(), Location, Source.GetScale3D());
	}

	// Back to local space (each bone relative to its parent).
	for (const FCompactPoseBoneIndex Bone : Pose.ForEachBoneIndex())
	{
		const FCompactPoseBoneIndex Parent = Bones.GetParentBoneIndex(Bone);
		Pose[Bone] = Parent.IsValid() ? Mirrored[Bone.GetInt()].GetRelativeTransform(Mirrored[Parent.GetInt()]) : Mirrored[Bone.GetInt()];
		Pose[Bone].NormalizeRotation();
	}
}

void FKadeAnimProxy::Sample(const UAnimSequence* Anim, float Time, bool bLoop, FPoseContext& Out)
{
	const float ClipTime = bLoop ? WrapTime(Time, Anim) : FMath::Min(Time, Anim->GetPlayLength());

	// "Extract root motion" = true locks the root bone in place for clips authored with forward motion
	// (the jogs). The capsule already moves Kade; the mesh should run on the spot.
	FAnimationPoseData PoseData(Out);
	Anim->GetAnimationPose(PoseData, FAnimExtractContext(static_cast<double>(ClipTime), true, FDeltaTimeRecord(), bLoop));
}

void FKadeAnimProxy::BlendInto(FPoseContext& Out, const FPoseContext& Other, float Weight, const TArray<bool>& Mask)
{
	for (const FCompactPoseBoneIndex Bone : Out.Pose.ForEachBoneIndex())
	{
		if (Mask.Num() == 0 || Mask[Bone.GetInt()])
		{
			Out.Pose[Bone].BlendWith(Other.Pose[Bone], Weight);
		}
	}
}

TArray<bool> FKadeAnimProxy::MakeMask(const FPoseContext& Pose, std::initializer_list<FName> Roots)
{
	const FBoneContainer& Bones = Pose.Pose.GetBoneContainer();
	TArray<FCompactPoseBoneIndex> RootIndices;
	for (const FName Root : Roots)
	{
		RootIndices.Add(FindBone(Bones, Root));
	}

	// Parents always come before children in a compact pose, so one pass is enough.
	TArray<bool> Mask;
	Mask.SetNumZeroed(Pose.Pose.GetNumBones());
	for (const FCompactPoseBoneIndex Bone : Pose.Pose.ForEachBoneIndex())
	{
		const FCompactPoseBoneIndex Parent = Bones.GetParentBoneIndex(Bone);
		Mask[Bone.GetInt()] = RootIndices.Contains(Bone) || (Parent.IsValid() && Mask[Parent.GetInt()]);
	}
	return Mask;
}

TArray<bool> FKadeAnimProxy::MakeUpperBodyMask(const FPoseContext& Pose) const
{
	// True for spine_01 and everything below it in the hierarchy (arms, head).
	// Parents always come before children in a compact pose, so one pass is enough.
	const FBoneContainer& Bones = Pose.Pose.GetBoneContainer();
	const FCompactPoseBoneIndex Spine = FindBone(Bones, UpperBodyRootBone);

	TArray<bool> Mask;
	Mask.SetNumZeroed(Pose.Pose.GetNumBones());
	for (const FCompactPoseBoneIndex Bone : Pose.Pose.ForEachBoneIndex())
	{
		const FCompactPoseBoneIndex Parent = Bones.GetParentBoneIndex(Bone);
		Mask[Bone.GetInt()] = (Bone == Spine) || (Parent.IsValid() && Mask[Parent.GetInt()]);
	}
	return Mask;
}

void FKadeAnimProxy::ApplyCrouch(FPoseContext& Output) const
{
	const FBoneContainer& Bones = Output.Pose.GetBoneContainer();
	const FCompactPoseBoneIndex Pelvis = FindBone(Bones, PelvisBone);
	FCompactPoseBoneIndex Leg[2][3];
	for (int32 Side = 0; Side < 2; ++Side)
	{
		for (int32 Part = 0; Part < 3; ++Part)
		{
			Leg[Side][Part] = FindBone(Bones, LegBones[Side][Part]);
			if (!Leg[Side][Part].IsValid())
			{
				return; // not the mannequin skeleton (or bones stripped by LOD): skip
			}
		}
	}
	if (!Pelvis.IsValid())
	{
		return;
	}

	// Remember where the feet are now (component space)...
	FCSPose<FCompactPose> Before;
	Before.InitPose(Output.Pose);
	FTransform FootTargets[2];
	for (int32 Side = 0; Side < 2; ++Side)
	{
		FootTargets[Side] = Before.GetComponentSpaceTransform(Leg[Side][2]);
	}

	// ...drop the hips (pelvis is a child of root, so its local Z is "up")...
	Output.Pose[Pelvis].AddToTranslation(FVector(0.f, 0.f, -CrouchHipDrop * CrouchWeight));

	// ...then bend each leg with two-bone IK so the foot lands back on its old spot.
	FCSPose<FCompactPose> After;
	After.InitPose(Output.Pose);
	TArray<FBoneTransform> Solved;
	for (int32 Side = 0; Side < 2; ++Side)
	{
		FTransform Hip  = After.GetComponentSpaceTransform(Leg[Side][0]);
		FTransform Knee = After.GetComponentSpaceTransform(Leg[Side][1]);
		FTransform Foot = After.GetComponentSpaceTransform(Leg[Side][2]);

		// Knees bend toward the mannequin's front (+Y in mesh space).
		const FVector KneeHint = Knee.GetLocation() + FVector(0.f, 60.f, 0.f);
		AnimationCore::SolveTwoBoneIK(Hip, Knee, Foot, KneeHint, FootTargets[Side].GetLocation(), false, 1.0, 1.0);
		Foot.SetRotation(FootTargets[Side].GetRotation()); // keep the foot flat

		Solved.Add(FBoneTransform(Leg[Side][0], Hip));
		Solved.Add(FBoneTransform(Leg[Side][1], Knee));
		Solved.Add(FBoneTransform(Leg[Side][2], Foot));
	}
	Solved.Sort([](const FBoneTransform& A, const FBoneTransform& B) { return A.BoneIndex < B.BoneIndex; });
	After.SafeSetCSBoneTransforms(Solved);
	FCSPose<FCompactPose>::ConvertComponentPosesToLocalPoses(MoveTemp(After), Output.Pose);
}

void FKadeAnimProxy::ApplyAimOffset(FPoseContext& Output) const
{
	if (!Anims.AimCenter || !Anims.AimUp || !Anims.AimDown)
	{
		return;
	}

	// Pick the two poses either side of the pitch and blend between them.
	const UAnimSequence* Toward = AimPitch >= 0.f ? Anims.AimUp.Get() : Anims.AimDown.Get();
	const float Alpha = FMath::Clamp(FMath::Abs(AimPitch), 0.f, 1.f);

	FPoseContext Additive(Output, /*expects additive*/ true);
	Sample(Anims.AimCenter, 0.f, false, Additive);
	if (Alpha > KINDA_SMALL_NUMBER)
	{
		FPoseContext Tilted(Output, true);
		Sample(Toward, 0.f, false, Tilted);
		BlendInto(Additive, Tilted, Alpha);
	}

	// While throwing the clip owns the upper body, so fade the aim tilt out. (The reload is added on top of the
	// arms, so the aim stays on: fading it used to turn the body slightly during every reload.)
	FAnimationPoseData Base(Output);
	FAnimationPoseData Offset(Additive);
	FAnimationRuntime::AccumulateMeshSpaceRotationAdditiveToLocalPose(Base, Offset, 1.f - ThrowWeight);
}
