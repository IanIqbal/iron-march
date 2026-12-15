// Iron March - bullets.

#include "IronProjectile.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "HealthComponent.h"
#include "IronExplosion.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "UObject/ConstructorHelpers.h"

AIronProjectile::AIronProjectile()
{
	PrimaryActorTick.bCanEverTick = false;
	InitialLifeSpan = 2.f; // bullets that miss everything clean themselves up

	// Collision rules (see class comment):
	//   WorldStatic  -> Block   (walls and floors stop the bullet)
	//   WorldDynamic -> Overlap (barrels; HandleOverlap decides)
	//   Pawn         -> Overlap (characters; HandleOverlap decides)
	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	Collision->InitSphereRadius(8.f);
	Collision->SetCollisionObjectType(ECC_WorldDynamic);
	Collision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Collision->SetCollisionResponseToAllChannels(ECR_Ignore);
	Collision->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	Collision->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Overlap);
	Collision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Collision->SetGenerateOverlapEvents(true);
	RootComponent = Collision;

	// A stretched sphere reads as a tracer.
	Visual = IronMarch::CreateShape(this, TEXT("Visual"), EIronShape::Sphere, Collision, FVector::ZeroVector, FVector(0.5f, 0.15f, 0.15f));
	Visual->SetCastShadow(false);

	Movement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Movement"));
	Movement->ProjectileGravityScale = 0.f;   // bullets fly straight
	Movement->bRotationFollowsVelocity = true;
	Movement->InitialSpeed = 4000.f;
	Movement->MaxSpeed = 0.f;                 // 0 = no limit
	Movement->bConstrainToPlane = true;       // stay on the play plane
	Movement->SetPlaneConstraintNormal(FVector(0.f, 1.f, 0.f));

	ImpactEffectClass = AIronExplosion::StaticClass();

	// Blood splats for hits on soldiers. Our copy plays once; the Vefects original loops forever.
	static ConstructorHelpers::FObjectFinder<UNiagaraSystem> BloodFinder(TEXT("/Game/IronMarch/VFX/NS_IronBloodHit.NS_IronBloodHit"));
	BloodSplatEffect = BloodFinder.Object;
}

AIronProjectile* AIronProjectile::Fire(APawn* Shooter, const FVector& Location, const FVector& Direction,
	float Damage, float Speed, float Size, const FLinearColor& Color, TSubclassOf<AIronProjectile> BulletClass)
{
	if (!Shooter || !Shooter->GetWorld())
	{
		return nullptr;
	}

	// "Deferred" spawn lets us set team, damage and speed BEFORE the bullet starts moving and checking overlaps.
	const FTransform SpawnTransform(Direction.Rotation(), Location);
	AIronProjectile* Bullet = Shooter->GetWorld()->SpawnActorDeferred<AIronProjectile>(
		BulletClass ? BulletClass.Get() : AIronProjectile::StaticClass(), SpawnTransform, Shooter, Shooter, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Bullet)
	{
		return nullptr;
	}

	Bullet->Team = UHealthComponent::GetTeamOf(Shooter);
	Bullet->Damage = Damage;
	Bullet->Color = Color;
	Bullet->Movement->InitialSpeed = Speed;
	Bullet->Movement->MaxSpeed = Speed;
	// Each projectile Blueprint sets its own shape and base scale on Visual (tracer, pellet, rocket...); Size scales it.
	Bullet->Visual->SetRelativeScale3D(Bullet->Visual->GetRelativeScale3D() * Size);

	UGameplayStatics::FinishSpawningActor(Bullet, SpawnTransform);
	return Bullet;
}

void AIronProjectile::BeginPlay()
{
	Super::BeginPlay();

	// Glowing tracer materials (M_IronTracer) are tinted in place; anything else falls back to the flat greybox colour.
	UMaterialInterface* Material = Visual->GetMaterial(0);
	if (Material && Material->GetBaseMaterial() && Material->GetBaseMaterial()->GetName() == TEXT("M_IronTracer"))
	{
		Visual->CreateDynamicMaterialInstance(0)->SetVectorParameterValue(TEXT("Color"), Color);
	}
	else
	{
		IronMarch::Paint(Visual, Color);
	}
	Collision->OnComponentBeginOverlap.AddDynamic(this, &AIronProjectile::HandleOverlap);
	Movement->OnProjectileStop.AddDynamic(this, &AIronProjectile::HandleStop);
}

void AIronProjectile::HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!OtherActor || OtherActor == GetInstigator() || IsActorBeingDestroyed())
	{
		return;
	}

	// Only things with health can be shot; everything else (triggers, other bullets) is ignored.
	const UHealthComponent* Health = OtherActor->FindComponentByClass<UHealthComponent>();
	if (!Health || Health->IsDead())
	{
		return;
	}

	// Fly through friends.
	if (Team != EIronTeam::Neutral && Health->Team == Team)
	{
		return;
	}

	// Enemy bullets fly through things only the player can damage (explosive barrels), instead of vanishing on them.
	if (Health->bOnlyPlayerCanDamage && Team != EIronTeam::Player)
	{
		return;
	}

	UGameplayStatics::ApplyDamage(OtherActor, Damage, GetInstigatorController(), this, UDamageType::StaticClass());

	// Soldiers (Kade, Conscripts, Snipers, Grenadiers) are Characters and bleed onto nearby surfaces.
	// The tank, its weak points and barrels are not. Rockets skip this: their explosion is the effect.
	if (OtherActor->IsA<ACharacter>() && ExplosionRadius <= 0.f)
	{
		SplatterBlood(GetActorLocation(), OtherActor);
	}
	Impact(GetActorLocation(), 25.f, Color);
}

void AIronProjectile::HandleStop(const FHitResult& ImpactResult)
{
	// Hit a wall or the floor.
	Impact(ImpactResult.ImpactPoint, 15.f, FLinearColor(0.6f, 0.6f, 0.6f));
}

void AIronProjectile::MakeExplosive(float InExplosionDamage, float InExplosionRadius, TSubclassOf<AIronExplosion> InExplosionClass)
{
	ExplosionDamage = InExplosionDamage;
	ExplosionRadius = InExplosionRadius;
	ExplosionClass = InExplosionClass;
}

void AIronProjectile::SplatterBlood(const FVector& WoundLocation, AActor* Victim)
{
	SplatterBloodAt(this, GetWorld(), WoundLocation, Victim, GetVelocity().GetSafeNormal(), 1.f, this);
}

void AIronProjectile::SplatterBloodAt(const AIronProjectile* Settings, UWorld* World, const FVector& WoundLocation,
	AActor* Victim, const FVector& ShotDirection, float Amount, const AActor* AlsoIgnore)
{
	if (!Settings || !Settings->BloodSplatEffect || !World)
	{
		return;
	}

	// Three places blood can land: the floor under the soldier, the backdrop wall behind them
	// (the camera sits on +Y, so "behind" is -Y), and whatever wall the shot (or blast) was heading for.
	const FVector Directions[] = { FVector::DownVector, FVector(0.f, -1.f, 0.f), ShotDirection.GetSafeNormal() };

	// Only level geometry counts as a surface, never other soldiers, the bullet or the victim.
	FCollisionObjectQueryParams SurfaceTypes(ECC_WorldStatic);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(IronBloodSplat), false, AlsoIgnore);
	Params.AddIgnoredActor(Victim);

	for (const FVector& Direction : Directions)
	{
		if (Direction.IsNearlyZero())
		{
			continue; // the shot had stopped, so it has no "ahead"
		}

		FHitResult Surface;
		if (!World->LineTraceSingleByObjectType(Surface, WoundLocation, WoundLocation + Direction * Settings->BloodSplatReach, SurfaceTypes, Params))
		{
			continue;
		}

		// Ground (normal pointing mostly up) gets the bigger, heavier splatter; walls get the normal amount.
		const bool bIsFloor = Surface.ImpactNormal.Z > 0.7f;
		const FIntPoint BaseCount = bIsFloor ? Settings->BloodFloorSplats : Settings->BloodWallSplats;
		const FIntPoint SplatCount(FMath::RoundToInt(BaseCount.X * Amount), FMath::RoundToInt(BaseCount.Y * Amount));
		const float Scale = Settings->BloodSplatScale * (bIsFloor ? Settings->BloodFloorScaleMultiplier : 1.f) * FMath::Sqrt(Amount);

		// The splat is authored lying on a floor (its up axis is the surface normal), so pointing its Z along
		// the hit normal lays it flat on any surface. Lift it 1 cm so it doesn't flicker inside the surface.
		// Spawned inactive so the settings below are in place before the burst fires.
		const FRotator OnSurface = FRotationMatrix::MakeFromZ(Surface.ImpactNormal).Rotator();
		UNiagaraComponent* Splat = UNiagaraFunctionLibrary::SpawnSystemAtLocation(World, Settings->BloodSplatEffect,
			Surface.ImpactPoint + Surface.ImpactNormal, OnSurface, FVector(Scale), true, false, ENCPoolMethod::AutoRelease);
		if (!Splat)
		{
			continue;
		}

		// These are the effect's own "User." parameters. Pooled components keep old values, so set all of them every time.
		Splat->SetVariableInt(TEXT("User.Spawn Burst Min"), SplatCount.X);
		Splat->SetVariableInt(TEXT("User.Spawn Burst Max"), SplatCount.Y);
		Splat->SetVariableFloat(TEXT("User.Lifetime Min"), Settings->BloodSplatLifetime);
		Splat->SetVariableFloat(TEXT("User.Lifetime Max"), Settings->BloodSplatLifetime);
		Splat->SetVariableFloat(TEXT("User.Lifetime Multiply"), 1.f); // so the lifetime above is plain seconds
		Splat->Activate(true);
	}
}

void AIronProjectile::Impact(const FVector& Location, float FlashSize, const FLinearColor& FlashColor)
{
	if (ExplosionRadius > 0.f)
	{
		// Rocket: radial damage. The shooter's own team is protected by the friendly-fire rule in UHealthComponent.
		AIronExplosion::Explode(GetWorld(), Location, ExplosionDamage, ExplosionRadius, this, GetInstigatorController(), ExplosionClass);
	}
	else
	{
		AIronExplosion::SpawnEffect(GetWorld(), Location, FlashSize, FlashColor, 0.1f, ImpactEffectClass);
	}
	Destroy();
}
