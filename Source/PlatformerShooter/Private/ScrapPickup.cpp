// Iron March - scrap pickup.

#include "ScrapPickup.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "IronMarchTypes.h"
#include "KadeCharacter.h"
#include "Kismet/GameplayStatics.h"

AScrapPickup::AScrapPickup()
{
	PrimaryActorTick.bCanEverTick = true;

	Trigger = CreateDefaultSubobject<USphereComponent>(TEXT("Trigger"));
	Trigger->InitSphereRadius(45.f);
	Trigger->SetCollisionProfileName(TEXT("Trigger"));
	RootComponent = Trigger;

	// The cylinder is turned to face the camera (which looks along -Y), so it reads as a coin/cog.
	Cog = IronMarch::CreateShape(this, TEXT("Cog"), EIronShape::Cylinder, Trigger, FVector::ZeroVector, FVector(0.38f, 0.38f, 0.1f));
	Cog->SetRelativeRotation(FRotator(0.f, 0.f, 90.f));
	// Roll 90 turns the cog's local -Z toward the camera, so the hub sits on the visible face.
	Hub = IronMarch::CreateShape(this, TEXT("Hub"), EIronShape::Cylinder, Cog, FVector(0.f, 0.f, -40.f), FVector(0.45f, 0.45f, 1.f));
}

void AScrapPickup::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	IronMarch::Paint(Cog, FLinearColor(0.55f, 0.5f, 0.42f));  // dull metal
	IronMarch::Paint(Hub, FLinearColor(0.95f, 0.65f, 0.1f)); // brass, so it pops against the ground
}

void AScrapPickup::BeginPlay()
{
	Super::BeginPlay();
	Trigger->OnComponentBeginOverlap.AddDynamic(this, &AScrapPickup::HandleOverlap);
	if (DespawnTime > 0.f)
	{
		SetLifeSpan(DespawnTime);
	}
}

void AScrapPickup::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Spin around the up axis (the coin flips) and bob a little.
	Age += DeltaSeconds;
	Cog->SetRelativeRotation(FRotator(0.f, Age * 180.f, 90.f));
	Cog->SetRelativeLocation(FVector(0.f, 0.f, FMath::Sin(Age * 4.f) * 6.f));

	// Magnet: slide toward Kade when he is close (and alive).
	const AKadeCharacter* Kade = Cast<AKadeCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (!Kade || Kade->IsDead())
	{
		return;
	}
	const FVector ToKade = Kade->GetActorLocation() - GetActorLocation();
	if (ToKade.Size() < MagnetRadius)
	{
		SetActorLocation(GetActorLocation() + ToKade.GetSafeNormal() * MagnetSpeed * DeltaSeconds, true);
	}
}

void AScrapPickup::HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	AKadeCharacter* Kade = Cast<AKadeCharacter>(OtherActor);
	if (Kade && !Kade->IsDead() && !IsActorBeingDestroyed())
	{
		Kade->AddScrap(Value);
		Destroy();
	}
}
