// Iron March - shared helpers.

#include "IronMarchTypes.h"

#include "Components/StaticMeshComponent.h"
#include "GameFramework/Actor.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "UObject/ConstructorHelpers.h"

FName IronMarch::HandBone(const AActor* Character, bool bRightHand)
{
	static const FName Right(TEXT("hand_r"));
	static const FName Left(TEXT("hand_l"));
	const bool bMirrored = Character && Character->GetActorForwardVector().X < 0.f; // facing left
	return (bRightHand != bMirrored) ? Right : Left;
}

FVector IronMarch::SnapToEightWay(const FVector& Direction)
{
	if (FMath::IsNearlyZero(Direction.X) && FMath::IsNearlyZero(Direction.Z))
	{
		return FVector(1.f, 0.f, 0.f);
	}

	// Angle on screen, then round it to a multiple of 45 degrees.
	const float Angle = FMath::Atan2(Direction.Z, Direction.X);
	const float Step = UE_PI / 4.f;
	const float Snapped = FMath::RoundToFloat(Angle / Step) * Step;

	// Snap tiny floating point errors (e.g. cos(90) = 0.0000001) to exactly zero.
	FVector Result(FMath::Cos(Snapped), 0.f, FMath::Sin(Snapped));
	if (FMath::IsNearlyZero(Result.X, 1e-4f)) { Result.X = 0.f; }
	if (FMath::IsNearlyZero(Result.Z, 1e-4f)) { Result.Z = 0.f; }
	return Result.GetSafeNormal();
}

FVector IronMarch::RotateInPlane(const FVector& Direction, float Degrees)
{
	const float Radians = FMath::DegreesToRadians(Degrees);
	const float Cos = FMath::Cos(Radians);
	const float Sin = FMath::Sin(Radians);
	return FVector(Direction.X * Cos - Direction.Z * Sin, 0.f, Direction.X * Sin + Direction.Z * Cos);
}

UStaticMeshComponent* IronMarch::CreateShape(UObject* Owner, FName Name, EIronShape Shape,
	USceneComponent* Parent, const FVector& Location, const FVector& Scale)
{
	const TCHAR* Path = TEXT("/Engine/BasicShapes/Cube.Cube");
	switch (Shape)
	{
	case EIronShape::Sphere:   Path = TEXT("/Engine/BasicShapes/Sphere.Sphere");     break;
	case EIronShape::Cylinder: Path = TEXT("/Engine/BasicShapes/Cylinder.Cylinder"); break;
	default: break;
	}

	// ConstructorHelpers only works while an object constructor is running.
	ConstructorHelpers::FObjectFinder<UStaticMesh> MeshFinder(Path);

	// Our own flat-colour material (a "Color" parameter wired to Base Color), so Paint() can tint it.
	ConstructorHelpers::FObjectFinder<UMaterialInterface> MaterialFinder(TEXT("/Game/IronMarch/Materials/M_IronGreybox.M_IronGreybox"));

	UStaticMeshComponent* Mesh = Owner->CreateDefaultSubobject<UStaticMeshComponent>(Name);
	Mesh->SetStaticMesh(MeshFinder.Object);
	if (MaterialFinder.Succeeded())
	{
		Mesh->SetMaterial(0, MaterialFinder.Object);
	}
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetGenerateOverlapEvents(false);
	Mesh->CanCharacterStepUpOn = ECB_No;
	Mesh->SetRelativeLocation(Location);
	Mesh->SetRelativeScale3D(Scale);
	if (Parent)
	{
		Mesh->SetupAttachment(Parent);
	}
	return Mesh;
}

void IronMarch::Paint(UStaticMeshComponent* Mesh, const FLinearColor& Color)
{
	if (!Mesh)
	{
		return;
	}

	// Always tint a dynamic instance of M_IronGreybox. If the mesh carries any other material
	// (e.g. one saved in the level before we switched materials), replace it.
	UMaterialInterface* Greybox = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/IronMarch/Materials/M_IronGreybox.M_IronGreybox"));
	UMaterialInstanceDynamic* Material = Cast<UMaterialInstanceDynamic>(Mesh->GetMaterial(0));
	if (Greybox && (!Material || Material->Parent != Greybox))
	{
		Material = UMaterialInstanceDynamic::Create(Greybox, Mesh);
		Mesh->SetMaterial(0, Material);
	}
	if (Material)
	{
		Material->SetVectorParameterValue(TEXT("Color"), Color);
	}
}

bool IronMarch::SpawnMuzzleFlash(const UObject* WorldContext, UNiagaraSystem* System,
	const FVector& Location, const FVector& Direction, float Scale)
{
	if (!System || !WorldContext)
	{
		return false;
	}

	// The NW_MuzzleFX flashes shoot along their local +X, so pointing X down the aim lines them up with the barrel.
	// Pooled, because the minigun fires many of these a second.
	UNiagaraFunctionLibrary::SpawnSystemAtLocation(WorldContext, System, Location, Direction.Rotation(), FVector(Scale),
		true, true, ENCPoolMethod::AutoRelease);
	return true;
}
