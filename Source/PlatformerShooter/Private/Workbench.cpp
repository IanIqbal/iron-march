// Iron March - workbench.

#include "Workbench.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "IronMarchHUD.h"
#include "IronMarchTypes.h"
#include "IronWeaponComponent.h"
#include "IronWeaponData.h"
#include "KadeCharacter.h"

AWorkbench::AWorkbench()
{
	// Wider trigger than a plain checkpoint: anywhere near the bench counts as "at the bench".
	Trigger->SetBoxExtent(FVector(220.f, 300.f, 300.f));
	Trigger->ShapeColor = FColor::Cyan;
	ReachedMessage = TEXT("WORKBENCH  -  GRENADES REFILLED");

	// A table behind the play plane (negative Y), so Kade walks in front of it.
	TableTop = IronMarch::CreateShape(this, TEXT("TableTop"), EIronShape::Cube, Base, FVector(0.f, -110.f, 95.f),   FVector(2.2f, 0.9f, 0.1f));
	LegLeft  = IronMarch::CreateShape(this, TEXT("LegLeft"),  EIronShape::Cube, Base, FVector(-95.f, -110.f, 45.f), FVector(0.12f, 0.8f, 0.9f));
	LegRight = IronMarch::CreateShape(this, TEXT("LegRight"), EIronShape::Cube, Base, FVector(95.f, -110.f, 45.f),  FVector(0.12f, 0.8f, 0.9f));
	Vise     = IronMarch::CreateShape(this, TEXT("Vise"),     EIronShape::Cube, Base, FVector(-60.f, -100.f, 115.f), FVector(0.3f, 0.25f, 0.3f));
	DogTag   = IronMarch::CreateShape(this, TEXT("DogTag"),   EIronShape::Cube, Base, FVector(80.f, -64.f, 70.f),  FVector(0.08f, 0.01f, 0.12f));
	DogTag->SetVisibility(false);

	// The flag pole sits at the end of the table.
	Pole->SetRelativeLocation(FVector(-150.f, -140.f, 160.f));
}

void AWorkbench::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	IronMarch::Paint(TableTop, FLinearColor(0.35f, 0.22f, 0.1f)); // wood
	IronMarch::Paint(LegLeft,  FLinearColor(0.25f, 0.15f, 0.07f));
	IronMarch::Paint(LegRight, FLinearColor(0.25f, 0.15f, 0.07f));
	IronMarch::Paint(Vise,     FLinearColor(0.2f, 0.3f, 0.45f));  // painted steel
	IronMarch::Paint(DogTag,   FLinearColor(0.85f, 0.85f, 0.8f)); // shiny tag
}

void AWorkbench::BeginPlay()
{
	Super::BeginPlay();
	Trigger->OnComponentBeginOverlap.AddDynamic(this, &AWorkbench::HandleBenchOverlap);
	Trigger->OnComponentEndOverlap.AddDynamic(this, &AWorkbench::HandleBenchEndOverlap);

	// Respawned here: the tag is already hanging.
	DogTag->SetVisibility(bActivated);
}

void AWorkbench::Activate(AKadeCharacter* Kade)
{
	// The ritual: one of the eleven tags goes on the bench before any work starts.
	DogTag->SetVisibility(true);

	Kade->RefillGrenades();
	if (UnlocksPrimary)
	{
		Kade->UnlockPrimary(UnlocksPrimary);
		ReachedMessage = FString::Printf(TEXT("WORKBENCH  -  %s UNLOCKED"), *UnlocksPrimary->DisplayName.ToString().ToUpper());
	}

	Super::Activate(Kade); // raise the flag, save progress, show the message
}

void AWorkbench::HandleBenchOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (AKadeCharacter* Kade = Cast<AKadeCharacter>(OtherActor))
	{
		Kade->SetNearbyWorkbench(this);
	}
}

void AWorkbench::HandleBenchEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	AKadeCharacter* Kade = Cast<AKadeCharacter>(OtherActor);
	if (Kade && Kade->GetNearbyWorkbench() == this)
	{
		Kade->SetNearbyWorkbench(nullptr);
	}
}

// =============================================================================
// Menu
// =============================================================================

void AWorkbench::OpenMenu(AKadeCharacter* Kade)
{
	if (!Kade || IsMenuOpen())
	{
		return;
	}
	User = Kade;
	SelectedRow = Row_Primary;
	LastResult.Reset();
	ResetBrowsingToFitted();
	Kade->SetActiveWorkbench(this);
}

void AWorkbench::CloseMenu()
{
	if (AKadeCharacter* Kade = User.Get())
	{
		// Save again, so mods bought here survive a death in the next fight.
		SaveProgress(Kade);
		Kade->SetActiveWorkbench(nullptr);
	}
	User.Reset();
}

void AWorkbench::MoveSelection(int32 Direction)
{
	SelectedRow = (SelectedRow + Direction + Row_Count) % Row_Count;
	LastResult.Reset();
}

void AWorkbench::Browse(int32 Direction)
{
	AKadeCharacter* Kade = User.Get();
	if (!Kade)
	{
		return;
	}
	LastResult.Reset();

	if (SelectedRow == Row_Primary)
	{
		// Swapping primary is free and instant.
		const TArray<TObjectPtr<UIronWeaponData>>& Primaries = Kade->GetUnlockedPrimaries();
		if (Primaries.Num() > 1)
		{
			const int32 Current = FMath::Max(0, Primaries.IndexOfByKey(Kade->GetWeapon()->GetPrimary()));
			Kade->GetWeapon()->EquipPrimary(Primaries[(Current + Direction + Primaries.Num()) % Primaries.Num()]);
			ResetBrowsingToFitted();
		}
	}
	else if (SelectedRow == Row_Barrel || SelectedRow == Row_Magazine)
	{
		const EIronModSlot Slot = SelectedRow == Row_Barrel ? EIronModSlot::Barrel : EIronModSlot::Magazine;
		const int32 Count = GetSlotOptions(Slot).Num();
		int32& Choice = SelectedRow == Row_Barrel ? BarrelChoice : MagazineChoice;
		Choice = (Choice + Direction + Count) % Count;
	}
}

void AWorkbench::Confirm()
{
	AKadeCharacter* Kade = User.Get();
	if (!Kade)
	{
		return;
	}
	if (SelectedRow == Row_Leave)
	{
		CloseMenu();
		return;
	}
	if (SelectedRow == Row_Primary)
	{
		Browse(+1); // confirm on the primary row also cycles, so a single button works
		return;
	}

	const EIronModSlot Slot = SelectedRow == Row_Barrel ? EIronModSlot::Barrel : EIronModSlot::Magazine;
	const TArray<UIronWeaponMod*> Options = GetSlotOptions(Slot);
	UIronWeaponMod* Mod = Options[SelectedRow == Row_Barrel ? BarrelChoice : MagazineChoice];

	if (Mod && !Kade->OwnsMod(Mod))
	{
		if (!Kade->SpendScrap(Mod->Cost))
		{
			LastResult = TEXT("NOT ENOUGH SCRAP");
			return;
		}
		Kade->AddOwnedMod(Mod);
		LastResult = FString::Printf(TEXT("BOUGHT %s"), *Mod->DisplayName.ToString().ToUpper());
	}
	else
	{
		LastResult = Mod ? FString::Printf(TEXT("FITTED %s"), *Mod->DisplayName.ToString().ToUpper()) : FString(TEXT("SLOT CLEARED"));
	}

	// Bought or already owned: bolt it on (shows on the gun straight away).
	Kade->GetWeapon()->FitMod(Slot, Mod);
}

TArray<UIronWeaponMod*> AWorkbench::GetSlotOptions(EIronModSlot Slot) const
{
	TArray<UIronWeaponMod*> Options;
	Options.Add(nullptr); // "none"
	const AKadeCharacter* Kade = User.Get();
	const UIronWeaponData* Primary = Kade ? Kade->GetWeapon()->GetPrimary() : nullptr;
	if (Primary)
	{
		for (UIronWeaponMod* Mod : Slot == EIronModSlot::Barrel ? Primary->BarrelMods : Primary->MagazineMods)
		{
			if (Mod)
			{
				Options.Add(Mod);
			}
		}
	}
	return Options;
}

void AWorkbench::ResetBrowsingToFitted()
{
	const AKadeCharacter* Kade = User.Get();
	if (!Kade)
	{
		return;
	}
	BarrelChoice = FMath::Max(0, GetSlotOptions(EIronModSlot::Barrel).IndexOfByKey(Kade->GetWeapon()->GetFittedMod(EIronModSlot::Barrel)));
	MagazineChoice = FMath::Max(0, GetSlotOptions(EIronModSlot::Magazine).IndexOfByKey(Kade->GetWeapon()->GetFittedMod(EIronModSlot::Magazine)));
}

int32 AWorkbench::GetScrap() const
{
	return User.IsValid() ? User->GetScrap() : 0;
}

FIronBenchRow AWorkbench::MakeModRow(EIronModSlot Slot, int32 Choice) const
{
	const AKadeCharacter* Kade = User.Get();
	const TArray<UIronWeaponMod*> Options = GetSlotOptions(Slot);
	const UIronWeaponMod* Mod = Options.IsValidIndex(Choice) ? Options[Choice] : nullptr;
	const bool bFitted = Kade && Kade->GetWeapon()->GetFittedMod(Slot) == Mod;

	FIronBenchRow Row;
	Row.Label = Slot == EIronModSlot::Barrel ? TEXT("BARREL") : TEXT("MAGAZINE");
	Row.Value = FString::Printf(TEXT("<  %s  >"), Mod ? *Mod->DisplayName.ToString().ToUpper() : TEXT("STANDARD"));
	Row.Detail = Mod ? Mod->Description.ToString() : FString(TEXT("No mod"));

	if (bFitted)
	{
		Row.Status = TEXT("FITTED");
	}
	else if (!Mod || (Kade && Kade->OwnsMod(Mod)))
	{
		Row.Status = TEXT("OWNED  -  JUMP TO FIT");
	}
	else
	{
		Row.Status = FString::Printf(TEXT("%d SCRAP  -  JUMP TO BUY"), Mod->Cost);
	}
	return Row;
}

void AWorkbench::GetMenuRows(TArray<FIronBenchRow>& OutRows) const
{
	OutRows.Reset();
	const AKadeCharacter* Kade = User.Get();
	if (!Kade)
	{
		return;
	}

	FIronBenchRow Primary;
	Primary.Label = TEXT("PRIMARY");
	const UIronWeaponData* Weapon = Kade->GetWeapon()->GetPrimary();
	Primary.Value = FString::Printf(TEXT("<  %s  >"), Weapon ? *Weapon->DisplayName.ToString().ToUpper() : TEXT("-"));
	Primary.Status = Kade->GetUnlockedPrimaries().Num() > 1 ? TEXT("LEFT / RIGHT TO SWAP") : TEXT("MORE GUNS AT LATER BENCHES");
	OutRows.Add(Primary);

	OutRows.Add(MakeModRow(EIronModSlot::Barrel, BarrelChoice));
	OutRows.Add(MakeModRow(EIronModSlot::Magazine, MagazineChoice));

	FIronBenchRow Leave;
	Leave.Label = TEXT("LEAVE");
	OutRows.Add(Leave);

	for (int32 Index = 0; Index < OutRows.Num(); ++Index)
	{
		OutRows[Index].bSelected = (Index == SelectedRow);
	}
}
