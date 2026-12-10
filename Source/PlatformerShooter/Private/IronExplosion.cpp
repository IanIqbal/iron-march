// Iron March - explosions.

#include "IronExplosion.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/DamageType.h"
#include "IronMarchTypes.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"

AIronExplosion::AIronExplosion()
{
	PrimaryActorTick.bCanEverTick = true;

	Ball = IronMarch::CreateShape(this, TEXT("Ball"), EIronShape::Sphere, nullptr, FVector::ZeroVector, FVector(0.01f));
	Ball->SetCastShadow(false);
	RootComponent = Ball;
}

void AIronExplosion::Explode(UWorld* World, const FVector& Location, float Damage, float Radius,
	AActor* DamageCauser, AController* InstigatedBy, TSubclassOf<AIronExplosion> EffectClass)
{
	if (!World)
	{
		return;
	}

	// Full damage inside half the radius, falling off to 30% at the edge.
	// The thing that exploded is ignored so it doesn't block its own blast.
	TArray<AActor*> IgnoreActors;
	if (DamageCauser)
	{
		IgnoreActors.Add(DamageCauser);
	}
	UGameplayStatics::ApplyRadialDamageWithFalloff(World, Damage, Damage * 0.3f, Location,
		Radius * 0.5f, Radius, 1.f, UIronExplosionDamage::StaticClass(), IgnoreActors, DamageCauser, InstigatedBy);

	SpawnFireball(World, Location, Radius * 0.8f, EffectClass);
}

void AIronExplosion::SpawnFireball(UWorld* World, const FVector& Location, float Radius, TSubclassOf<AIronExplosion> EffectClass)
{
	if (!World)
	{
		return;
	}

	// The Niagara effect lives on the class defaults (set in BP_IronExplosion), so no actor is needed for it.
	const AIronExplosion* Defaults = EffectClass ? EffectClass->GetDefaultObject<AIronExplosion>() : GetDefault<AIronExplosion>();
	if (Defaults && Defaults->ExplosionEffect)
	{
		const float Scale = Radius / Defaults->EffectReferenceRadius;
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(World, Defaults->ExplosionEffect, Location, FRotator::ZeroRotator, FVector(Scale),
			true, true, ENCPoolMethod::AutoRelease);
		return;
	}
	SpawnEffect(World, Location, Radius, FLinearColor(1.f, 0.45f, 0.05f), 0.35f, EffectClass);
}

void AIronExplosion::SpawnEffect(UWorld* World, const FVector& Location, float Radius, const FLinearColor& Color, float Duration,
	TSubclassOf<AIronExplosion> EffectClass)
{
	if (!World)
	{
		return;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (AIronExplosion* Effect = World->SpawnActor<AIronExplosion>(
		EffectClass ? EffectClass.Get() : AIronExplosion::StaticClass(), Location, FRotator::ZeroRotator, Params))
	{
		Effect->MaxRadius = Radius;
		Effect->Duration = Duration;
		Effect->Color = Color;
		IronMarch::Paint(Effect->Ball, Color);
	}
}

void AIronExplosion::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	Elapsed += DeltaSeconds;
	const float Alpha = FMath::Clamp(Elapsed / Duration, 0.f, 1.f);

	// Grow fast at the start, slow at the end ("ease out"). The sphere mesh is 100 cm wide, so scale 1 = radius 50.
	const float Grow = 1.f - FMath::Square(1.f - Alpha);
	SetActorScale3D(FVector(FMath::Max(Grow * MaxRadius / 50.f, 0.01f)));

	if (Alpha >= 1.f)
	{
		Destroy();
	}
}
