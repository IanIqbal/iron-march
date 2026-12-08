// Iron March - medkit pickup.

#include "MedkitPickup.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "HealthComponent.h"
#include "IronMarchTypes.h"

AMedkitPickup::AMedkitPickup()
{
	PrimaryActorTick.bCanEverTick = true; // only to bob up and down so it catches the eye

	Trigger = CreateDefaultSubobject<USphereComponent>(TEXT("Trigger"));
	Trigger->InitSphereRadius(70.f);
	Trigger->SetCollisionProfileName(TEXT("Trigger"));
	RootComponent = Trigger;

	// White box with a red cross on the side facing the camera (the camera looks along -Y).
	Box    = IronMarch::CreateShape(this, TEXT("Box"),    EIronShape::Cube, Trigger, FVector::ZeroVector,        FVector(0.5f, 0.3f, 0.4f));
	CrossH = IronMarch::CreateShape(this, TEXT("CrossH"), EIronShape::Cube, Trigger, FVector(0.f, 16.f, 0.f), FVector(0.32f, 0.02f, 0.1f));
	CrossV = IronMarch::CreateShape(this, TEXT("CrossV"), EIronShape::Cube, Trigger, FVector(0.f, 16.f, 0.f), FVector(0.1f, 0.02f, 0.3f));
}

void AMedkitPickup::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	IronMarch::Paint(Box, FLinearColor(0.9f, 0.9f, 0.9f));
	IronMarch::Paint(CrossH, FLinearColor(0.9f, 0.05f, 0.05f));
	IronMarch::Paint(CrossV, FLinearColor(0.9f, 0.05f, 0.05f));
}

void AMedkitPickup::BeginPlay()
{
	Super::BeginPlay();
	Trigger->OnComponentBeginOverlap.AddDynamic(this, &AMedkitPickup::HandleOverlap);
}

void AMedkitPickup::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	SpinTime += DeltaSeconds;
	const FVector Bob(0.f, 0.f, FMath::Sin(SpinTime * 3.f) * 8.f);
	Box->SetRelativeLocation(Bob);
	CrossH->SetRelativeLocation(Bob + FVector(0.f, 16.f, 0.f));
	CrossV->SetRelativeLocation(Bob + FVector(0.f, 16.f, 0.f));

	// If Kade is standing on it at full health and then gets hurt, let him pick it up without stepping off.
	TArray<AActor*> Overlapping;
	Trigger->GetOverlappingActors(Overlapping);
	for (AActor* Other : Overlapping)
	{
		TryPickUp(Other);
	}
}

void AMedkitPickup::HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	TryPickUp(OtherActor);
}

void AMedkitPickup::TryPickUp(AActor* Other)
{
	if (!Other || IsActorBeingDestroyed())
	{
		return;
	}
	UHealthComponent* Health = Other->FindComponentByClass<UHealthComponent>();
	if (Health && Health->Team == EIronTeam::Player && Health->Heal(HealAmount))
	{
		Destroy(); // only used up if it actually healed
	}
}
