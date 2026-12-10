// Iron March - explosive barrel. Only Kade can set it off (directly, or through a chain of barrels he started).

#include "ExplosiveBarrel.h"

#include "Components/StaticMeshComponent.h"
#include "GameFramework/Controller.h"
#include "HealthComponent.h"
#include "IronExplosion.h"
#include "IronMarchTypes.h"
#include "TimerManager.h"

AExplosiveBarrel::AExplosiveBarrel()
{
	PrimaryActorTick.bCanEverTick = false;

	// 70 cm wide cylinder; its height comes from BarrelHeight (see OnConstruction).
	Mesh = IronMarch::CreateShape(this, TEXT("Mesh"), EIronShape::Cylinder, nullptr, FVector::ZeroVector, FVector(0.7f, 0.7f, 1.1f));
	RootComponent = Mesh;

	// Barrels are solid (characters bump into them) and bullets can touch them.
	Mesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Mesh->SetGenerateOverlapEvents(true);

	Health = CreateDefaultSubobject<UHealthComponent>(TEXT("Health"));
	Health->MaxHealth = 10.f; // any single bullet sets it off
	Health->Team = EIronTeam::Neutral;
	Health->bOnlyPlayerCanDamage = true; // enemies' stray shots and grenades don't set barrels off: they're Kade's tool
}

void AExplosiveBarrel::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Mesh->SetRelativeScale3D(FVector(0.7f, 0.7f, BarrelHeight / 100.f));
	IronMarch::Paint(Mesh, FLinearColor(0.8f, 0.05f, 0.02f)); // bright red = "shoot me"
}

void AExplosiveBarrel::BeginPlay()
{
	Super::BeginPlay();
	Health->OnDeath.AddDynamic(this, &AExplosiveBarrel::HandleDeath);
}

void AExplosiveBarrel::HandleDeath(AController* Killer)
{
	KillerController = Killer;
	GetWorldTimerManager().SetTimer(ExplodeTimer, this, &AExplosiveBarrel::Explode, ChainDelay, false);
}

void AExplosiveBarrel::Explode()
{
	AIronExplosion::Explode(GetWorld(), GetActorLocation(), ExplosionDamage, ExplosionRadius, this, KillerController.Get(), ExplosionClass);
	Destroy();
}
