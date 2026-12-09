// Iron March - checkpoint.

#include "Checkpoint.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "IronMarchGameInstance.h"
#include "IronMarchHUD.h"
#include "IronMarchTypes.h"
#include "KadeCharacter.h"

namespace
{
	const FLinearColor FlagRed(0.7f, 0.08f, 0.05f);
	const FLinearColor FlagGreen(0.1f, 0.85f, 0.2f);
}

ACheckpoint::ACheckpoint()
{
	PrimaryActorTick.bCanEverTick = false;

	// The actor sits on the floor. A tall thin box across the play plane: crossing it counts.
	Base = CreateDefaultSubobject<USceneComponent>(TEXT("Base"));
	RootComponent = Base;

	Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger"));
	Trigger->SetupAttachment(Base);
	Trigger->SetRelativeLocation(FVector(0.f, 0.f, 300.f));
	Trigger->InitBoxExtent(FVector(60.f, 300.f, 300.f));
	Trigger->SetCollisionProfileName(TEXT("Trigger"));
	Trigger->ShapeColor = FColor::Green;

	// Flag pole stands behind the play plane (negative Y) so it never hides the action.
	Pole = IronMarch::CreateShape(this, TEXT("Pole"), EIronShape::Cylinder, Base, FVector(0.f, -140.f, 160.f), FVector(0.08f, 0.08f, 3.2f));
	Flag = IronMarch::CreateShape(this, TEXT("Flag"), EIronShape::Cube,     Base, FVector(35.f, -140.f, 90.f), FVector(0.65f, 0.03f, 0.4f));
}

void ACheckpoint::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	IronMarch::Paint(Pole, FLinearColor(0.35f, 0.35f, 0.35f));
	SetFlagRaised(bActivated);
}

void ACheckpoint::BeginPlay()
{
	Super::BeginPlay();
	Trigger->OnComponentBeginOverlap.AddDynamic(this, &ACheckpoint::HandleOverlap);

	// After a respawn, this checkpoint (and every one before it) is already done.
	if (const UIronMarchGameInstance* GameInstance = GetGameInstance<UIronMarchGameInstance>())
	{
		if (GetActorLocation().X <= GameInstance->GetCheckpointX(this) + 1.f)
		{
			bActivated = true;
			SetFlagRaised(true);
		}
	}
}

void ACheckpoint::HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	AKadeCharacter* Kade = Cast<AKadeCharacter>(OtherActor);
	if (!bActivated && Kade && !Kade->IsDead())
	{
		Activate(Kade);
	}
}

void ACheckpoint::Activate(AKadeCharacter* Kade)
{
	bActivated = true;
	SetFlagRaised(true);
	SaveProgress(Kade);
	AIronMarchHUD::ShowToast(this, ReachedMessage);
}

void ACheckpoint::SaveProgress(AKadeCharacter* Kade) const
{
	if (UIronMarchGameInstance* GameInstance = GetGameInstance<UIronMarchGameInstance>())
	{
		const FTransform Respawn(FRotator::ZeroRotator, GetActorTransform().TransformPosition(RespawnOffset));
		GameInstance->SaveCheckpoint(this, Respawn, Kade->MakeLoadout());
	}
}

void ACheckpoint::SetFlagRaised(bool bRaised)
{
	// Raised: green flag at the top of the pole. Lowered: red flag near the bottom.
	const FVector PoleLocation = Pole->GetRelativeLocation();
	Flag->SetRelativeLocation(FVector(PoleLocation.X + 35.f, PoleLocation.Y, bRaised ? 290.f : 90.f));
	IronMarch::Paint(Flag, bRaised ? FlagGreen : FlagRed);
}
