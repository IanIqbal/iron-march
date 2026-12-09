// Iron March - kill zone.

#include "KillZone.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DamageEvents.h"
#include "HealthComponent.h"
#include "IronMarchHUD.h"
#include "IronMarchTypes.h"
#include "KadeCharacter.h"
#include "Kismet/GameplayStatics.h"

AKillZone::AKillZone()
{
	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	Box->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Box->SetGenerateOverlapEvents(true);
	RootComponent = Box;

	Water = IronMarch::CreateShape(this, TEXT("Water"), EIronShape::Cube, Box, FVector::ZeroVector, FVector::OneVector);
}

void AKillZone::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	// Resize the box and lay the 20 cm thick water slab along its top, a little below the surface.
	Box->SetBoxExtent(HalfSize);
	Water->SetRelativeLocation(FVector(0.f, 0.f, HalfSize.Z - 30.f));
	Water->SetRelativeScale3D(FVector(HalfSize.X / 50.f, HalfSize.Y / 50.f, 0.2f));
	IronMarch::Paint(Water, WaterColor);
}

void AKillZone::BeginPlay()
{
	Super::BeginPlay();
	Box->OnComponentBeginOverlap.AddDynamic(this, &AKillZone::HandleOverlap);
}

void AKillZone::HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	// Only things with health die here (Kade, soldiers); bullets and pickups just vanish into the water.
	const UHealthComponent* Health = OtherActor ? OtherActor->FindComponentByClass<UHealthComponent>() : nullptr;
	if (!Health || Health->IsDead())
	{
		return;
	}
	if (Cast<AKadeCharacter>(OtherActor) && !DeathMessage.IsEmpty())
	{
		AIronMarchHUD::ShowToast(this, DeathMessage, 2.f);
	}
	// A Neutral causer with no controller: the team rules let it hurt anyone.
	UGameplayStatics::ApplyDamage(OtherActor, 1000000.f, nullptr, this, nullptr);
}
