// Iron March - grenades.

#include "IronGrenade.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "HealthComponent.h"
#include "IronExplosion.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

AIronGrenade::AIronGrenade()
{
	PrimaryActorTick.bCanEverTick = false;

	// Bounces off the level and barrels, notices characters it touches.
	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	Collision->InitSphereRadius(12.f);
	Collision->SetCollisionObjectType(ECC_WorldDynamic);
	Collision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Collision->SetCollisionResponseToAllChannels(ECR_Ignore);
	Collision->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	Collision->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Block);
	Collision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Collision->SetGenerateOverlapEvents(true);
	RootComponent = Collision;

	Visual = IronMarch::CreateShape(this, TEXT("Visual"), EIronShape::Sphere, Collision, FVector::ZeroVector, FVector(0.25f));

	Movement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Movement"));
	Movement->InitialSpeed = 0.f;                 // we set Velocity directly in Throw()
	Movement->bInitialVelocityInLocalSpace = false;
	Movement->ProjectileGravityScale = GravityScale;
	Movement->bShouldBounce = true;
	Movement->Bounciness = 0.35f;
	Movement->Friction = 0.5f;
	Movement->bConstrainToPlane = true;
	Movement->SetPlaneConstraintNormal(FVector(0.f, 1.f, 0.f));

	ExplosionClass = AIronExplosion::StaticClass();
}

AIronGrenade* AIronGrenade::Throw(APawn* Thrower, const FVector& Location, const FVector& Velocity, TSubclassOf<AIronGrenade> GrenadeClass)
{
	if (!Thrower || !Thrower->GetWorld())
	{
		return nullptr;
	}

	const FTransform SpawnTransform(FRotator::ZeroRotator, Location);
	AIronGrenade* Grenade = Thrower->GetWorld()->SpawnActorDeferred<AIronGrenade>(
		GrenadeClass ? GrenadeClass.Get() : AIronGrenade::StaticClass(), SpawnTransform, Thrower, Thrower, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Grenade)
	{
		return nullptr;
	}

	Grenade->Team = UHealthComponent::GetTeamOf(Thrower);
	Grenade->Movement->Velocity = Velocity;
	UGameplayStatics::FinishSpawningActor(Grenade, SpawnTransform);
	return Grenade;
}

void AIronGrenade::BeginPlay()
{
	Super::BeginPlay();

	IronMarch::Paint(Visual, FLinearColor(0.15f, 0.25f, 0.1f));
	Collision->OnComponentBeginOverlap.AddDynamic(this, &AIronGrenade::HandleOverlap);
	GetWorldTimerManager().SetTimer(FuseTimer, this, &AIronGrenade::Explode, FuseTime, false);
}

void AIronGrenade::Configure(float InDamage, float InRadius, float InFuseTime, const FLinearColor& Color)
{
	Damage = InDamage;
	Radius = InRadius;
	FuseTime = InFuseTime;
	IronMarch::Paint(Visual, Color);
	GetWorldTimerManager().SetTimer(FuseTimer, this, &AIronGrenade::Explode, FuseTime, false);
}

void AIronGrenade::HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	// Direct hit on someone from the other team: explode now.
	if (!OtherActor || OtherActor == GetInstigator())
	{
		return;
	}
	const UHealthComponent* Health = OtherActor->FindComponentByClass<UHealthComponent>();
	if (Health && !Health->IsDead() && Health->Team != Team)
	{
		Explode();
	}
}

void AIronGrenade::Explode()
{
	if (bExploded)
	{
		return;
	}
	bExploded = true;

	AIronExplosion::Explode(GetWorld(), GetActorLocation(), Damage, Radius, this, GetInstigatorController(), ExplosionClass);
	Destroy();
}
