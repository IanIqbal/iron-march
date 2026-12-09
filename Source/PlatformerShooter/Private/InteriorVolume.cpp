// Iron March - cutaway interiors.

#include "InteriorVolume.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "KadeCharacter.h"
#include "Materials/MaterialInstanceDynamic.h"

AInteriorVolume::AInteriorVolume()
{
	PrimaryActorTick.bCanEverTick = true;

	Area = CreateDefaultSubobject<UBoxComponent>(TEXT("Area"));
	Area->InitBoxExtent(FVector(400.f, 300.f, 250.f));
	Area->SetCollisionProfileName(TEXT("Trigger"));
	Area->ShapeColor = FColor::Yellow;
	RootComponent = Area;
}

void AInteriorVolume::BeginPlay()
{
	Super::BeginPlay();
	Area->OnComponentBeginOverlap.AddDynamic(this, &AInteriorVolume::HandleBeginOverlap);
	Area->OnComponentEndOverlap.AddDynamic(this, &AInteriorVolume::HandleEndOverlap);

	// Swap every facade material for a dynamic copy we can animate.
	for (AActor* Facade : FacadeActors)
	{
		if (!Facade)
		{
			continue;
		}
		TArray<UStaticMeshComponent*> Meshes;
		Facade->GetComponents(Meshes);
		for (UStaticMeshComponent* Mesh : Meshes)
		{
			for (int32 Slot = 0; Slot < Mesh->GetNumMaterials(); ++Slot)
			{
				if (UMaterialInstanceDynamic* Material = Mesh->CreateAndSetMaterialInstanceDynamic(Slot))
				{
					Material->SetScalarParameterValue(TEXT("Fade"), 0.f);
					FacadeMaterials.Add(Material);
				}
			}
		}
	}
}

void AInteriorVolume::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (FMath::IsNearlyEqual(Fade, TargetFade))
	{
		return;
	}
	Fade = FMath::FInterpConstantTo(Fade, TargetFade, DeltaSeconds, FadeSpeed);
	for (UMaterialInstanceDynamic* Material : FacadeMaterials)
	{
		Material->SetScalarParameterValue(TEXT("Fade"), Fade);
	}
}

void AInteriorVolume::HandleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (AKadeCharacter* Kade = Cast<AKadeCharacter>(OtherActor))
	{
		TargetFade = 1.f;
		Kade->SetCameraDistanceOverride(InteriorCameraDistance);
	}
}

void AInteriorVolume::HandleEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (AKadeCharacter* Kade = Cast<AKadeCharacter>(OtherActor))
	{
		TargetFade = 0.f;
		Kade->SetCameraDistanceOverride(0.f); // back to normal
	}
}
