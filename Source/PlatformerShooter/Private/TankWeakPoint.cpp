// Iron March - tank weak point.

#include "TankWeakPoint.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "HealthComponent.h"
#include "IronMarchTypes.h"

ATankWeakPoint::ATankWeakPoint()
{
	PrimaryActorTick.bCanEverTick = true;

	// Like a barrel: solid to characters and grenades, and bullets overlap it (see AIronProjectile).
	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	Box->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Box->SetGenerateOverlapEvents(true);
	RootComponent = Box;

	Visual = IronMarch::CreateShape(this, TEXT("Visual"), EIronShape::Cube, Box, FVector::ZeroVector, FVector(1.f));

	Health = CreateDefaultSubobject<UHealthComponent>(TEXT("Health"));
	Health->Team = EIronTeam::Enemy;
}

void ATankWeakPoint::Setup(const FVector& HalfSize, float MaxHealth, const FLinearColor& Color)
{
	Box->SetBoxExtent(HalfSize);
	Visual->SetRelativeScale3D(HalfSize / 50.f); // the cube mesh is 100 cm, half extents are half of that
	Health->MaxHealth = MaxHealth;
	BaseColor = Color;
	IronMarch::Paint(Visual, BaseColor);
	Health->OnHealthChanged.AddDynamic(this, &ATankWeakPoint::HandleHealthChanged);
}

void ATankWeakPoint::SetExposed(bool bExposed)
{
	bIsExposed = bExposed;
	Box->SetCollisionEnabled(bExposed ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
	Visual->SetVisibility(bExposed);
}

void ATankWeakPoint::HandleHealthChanged(float CurrentHealth, float MaxHealth)
{
	FlashTime = 0.06f;
}

void ATankWeakPoint::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bIsExposed)
	{
		return;
	}

	// Pulse gently so "shoot here" reads at a glance; flash white on every hit.
	PulseTime += DeltaSeconds;
	FlashTime -= DeltaSeconds;
	const float Pulse = 0.75f + 0.25f * FMath::Sin(PulseTime * 6.f);
	IronMarch::Paint(Visual, FlashTime > 0.f ? FLinearColor::White : BaseColor * Pulse);
}
