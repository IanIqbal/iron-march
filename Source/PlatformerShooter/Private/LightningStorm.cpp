// Iron March - lightning storm.

#include "LightningStorm.h"

#include "Components/LightComponent.h"
#include "Engine/Light.h"
#include "Kismet/GameplayStatics.h"

ALightningStorm::ALightningStorm()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ALightningStorm::BeginPlay()
{
	Super::BeginPlay();
	if (FlashLight && FlashLight->GetLightComponent())
	{
		NormalIntensity = FlashLight->GetLightComponent()->Intensity;
	}
	NextStrike = FMath::FRandRange(1.f, MinInterval);
}

void ALightningStorm::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	ULightComponent* Light = FlashLight ? FlashLight->GetLightComponent() : nullptr;
	if (!Light)
	{
		return;
	}

	if (StrikeTime < 0.f)
	{
		NextStrike -= DeltaSeconds;
		if (NextStrike <= 0.f)
		{
			StrikeTime = 0.f;
			bThunderPlayed = false;
		}
		return;
	}

	// A strike: two sharp flashes (0-0.1 s and 0.18-0.4 s), each fading out quickly.
	StrikeTime += DeltaSeconds;
	float Flash = 0.f;
	if (StrikeTime < 0.1f)
	{
		Flash = 1.f - StrikeTime / 0.1f;
	}
	else if (StrikeTime > 0.18f && StrikeTime < 0.4f)
	{
		Flash = 1.f - (StrikeTime - 0.18f) / 0.22f;
	}
	Light->SetIntensity(FMath::Lerp(NormalIntensity, FlashIntensity, Flash));

	// Thunder arrives a little after the light.
	if (!bThunderPlayed && StrikeTime > 0.6f)
	{
		bThunderPlayed = true;
		if (ThunderSound)
		{
			UGameplayStatics::PlaySound2D(this, ThunderSound, FMath::FRandRange(0.7f, 1.f), FMath::FRandRange(0.85f, 1.1f));
		}
	}

	if (StrikeTime > 0.7f)
	{
		Light->SetIntensity(NormalIntensity);
		StrikeTime = -1.f;
		NextStrike = FMath::FRandRange(MinInterval, MaxInterval);
	}
}
