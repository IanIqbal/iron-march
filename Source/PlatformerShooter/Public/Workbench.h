// Iron March - the field workbench: swap primary, buy and fit mods, refill grenades. Also a checkpoint.

#pragma once

#include "CoreMinimal.h"
#include "Checkpoint.h"
#include "IronWeaponData.h"
#include "Workbench.generated.h"

class UIronWeaponData;
class UIronWeaponMod;

/** One line of the workbench menu, ready for the HUD to draw. */
struct FIronBenchRow
{
	FString Label;     // "BARREL"
	FString Value;     // "< LONG BARREL >"
	FString Status;    // "40 SCRAP - PRESS JUMP TO BUY"
	FString Detail;    // "+30% damage, tighter spread"
	bool bSelected = false;
};

/**
 * Walking up to the bench the first time: Kade hangs a dog tag on it (the story ritual), grenades refill,
 * an optional new primary unlocks, and progress is saved like any checkpoint.
 * Press Interact to open the menu. While it is open, Kade's input drives the menu instead of Kade:
 *   up/down = pick a row, left/right = browse, Jump/Fire = buy or fit, Interact/Crouch = leave.
 */
UCLASS()
class PLATFORMERSHOOTER_API AWorkbench : public ACheckpoint
{
	GENERATED_BODY()

public:
	AWorkbench();

	virtual void OnConstruction(const FTransform& Transform) override;

	/** A primary that becomes available here (GDD: SMG at the Stage 2 bench, Shotgun at Stage 3). */
	UPROPERTY(EditAnywhere, Category = "Workbench")
	TObjectPtr<UIronWeaponData> UnlocksPrimary;

	// --- Menu, driven by Kade's input ---------------------------------------
	void OpenMenu(AKadeCharacter* Kade);
	void CloseMenu();
	bool IsMenuOpen() const { return User.IsValid(); }

	void MoveSelection(int32 Direction); // -1 = up, +1 = down
	void Browse(int32 Direction);        // -1 = left, +1 = right
	void Confirm();

	/** The menu as text, for the HUD. */
	void GetMenuRows(TArray<FIronBenchRow>& OutRows) const;
	int32 GetScrap() const;

	/** What the last button press did ("BOUGHT LONG BARREL", "NOT ENOUGH SCRAP"). */
	const FString& GetLastResult() const { return LastResult; }

protected:
	virtual void BeginPlay() override;
	virtual void Activate(AKadeCharacter* Kade) override;

private:
	enum ERow : int32 { Row_Primary, Row_Barrel, Row_Magazine, Row_Leave, Row_Count };

	/** The choices for a mod slot on the current primary. Index 0 is always "none" (null). */
	TArray<UIronWeaponMod*> GetSlotOptions(EIronModSlot Slot) const;
	FIronBenchRow MakeModRow(EIronModSlot Slot, int32 Choice) const;
	void ResetBrowsingToFitted();

	UFUNCTION()
	void HandleBenchOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void HandleBenchEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	// --- Greybox bench ---
	UPROPERTY(VisibleAnywhere, Category = "Visual")
	TObjectPtr<UStaticMeshComponent> TableTop;

	UPROPERTY(VisibleAnywhere, Category = "Visual")
	TObjectPtr<UStaticMeshComponent> LegLeft;

	UPROPERTY(VisibleAnywhere, Category = "Visual")
	TObjectPtr<UStaticMeshComponent> LegRight;

	UPROPERTY(VisibleAnywhere, Category = "Visual")
	TObjectPtr<UStaticMeshComponent> Vise;

	/** One of Hollow Company's eleven dog tags. Appears when Kade reaches the bench. */
	UPROPERTY(VisibleAnywhere, Category = "Visual")
	TObjectPtr<UStaticMeshComponent> DogTag;

	// --- Menu state ---
	TWeakObjectPtr<AKadeCharacter> User;
	int32 SelectedRow = Row_Primary;
	int32 BarrelChoice = 0;
	int32 MagazineChoice = 0;
	FString LastResult; // "BOUGHT LONG BARREL", shown under the menu
};
