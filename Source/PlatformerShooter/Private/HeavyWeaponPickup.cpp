// Iron March - heavy weapon pickup.

#include "HeavyWeaponPickup.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "IronMarchTypes.h"
#include "IronWeaponData.h"
#include "KadeCharacter.h"

AHeavyWeaponPickup::AHeavyWeaponPickup()
{
	PrimaryActorTick.bCanEverTick = true;

	// Place the actor at floor level: the crate sits on the floor, the gun floats above it.
	Trigger = CreateDefaultSubobject<USphereComponent>(TEXT("Trigger"));
	Trigger->InitSphereRadius(90.f);
	Trigger->SetCollisionProfileName(TEXT("Trigger"));
	RootComponent = Trigger;

	Crate    = IronMarch::CreateShape(this, TEXT("Crate"),    EIronShape::Cube, Trigger, FVector(0.f, 0.f, 25.f), FVector(0.9f, 0.5f, 0.5f));
	Stripe   = IronMarch::CreateShape(this, TEXT("Stripe"),   EIronShape::Cube, Trigger, FVector(0.f, 26.f, 25.f), FVector(0.92f, 0.02f, 0.12f));
	GunModel = IronMarch::CreateShape(this, TEXT("GunModel"), EIronShape::Cube, Trigger, FVector(0.f, 0.f, 90.f), FVector(1.f, 0.2f, 0.2f));
}

void AHeavyWeaponPickup::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	IronMarch::Paint(Crate, FLinearColor(0.22f, 0.25f, 0.12f));  // army crate
	IronMarch::Paint(Stripe, FLinearColor(1.f, 0.75f, 0.f));    // hazard yellow
	if (Weapon)
	{
		GunModel->SetRelativeScale3D(Weapon->GunScale);
		IronMarch::Paint(GunModel, Weapon->GunColor);
	}
}

void AHeavyWeaponPickup::BeginPlay()
{
	Super::BeginPlay();
	Trigger->OnComponentBeginOverlap.AddDynamic(this, &AHeavyWeaponPickup::HandleOverlap);
}

void AHeavyWeaponPickup::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Slowly turn and bob so it catches the eye.
	Age += DeltaSeconds;
	GunModel->SetRelativeLocation(FVector(0.f, 0.f, 90.f + FMath::Sin(Age * 3.f) * 8.f));
	GunModel->SetRelativeRotation(FRotator(0.f, Age * 70.f, 0.f));
}

void AHeavyWeaponPickup::HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	AKadeCharacter* Kade = Cast<AKadeCharacter>(OtherActor);
	if (Kade && !Kade->IsDead() && Weapon && !IsActorBeingDestroyed())
	{
		Kade->GiveHeavyWeapon(Weapon);
		Destroy();
	}
}
