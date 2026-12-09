// Iron March - HUD.

#include "IronMarchHUD.h"

#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HealthComponent.h"
#include "IronWeaponComponent.h"
#include "IronWeaponData.h"
#include "KadeCharacter.h"
#include "Kismet/GameplayStatics.h"
#include "Workbench.h"

namespace
{
	const FLinearColor HudYellow(1.f, 0.85f, 0.2f);
	const FLinearColor HudPanel(0.f, 0.f, 0.f, 0.65f);
}

void AIronMarchHUD::ShowToast(const UObject* WorldContext, const FString& Message, float Seconds)
{
	const APlayerController* PC = UGameplayStatics::GetPlayerController(WorldContext, 0);
	if (AIronMarchHUD* HUD = PC ? Cast<AIronMarchHUD>(PC->GetHUD()) : nullptr)
	{
		HUD->ToastText = Message;
		HUD->ToastEndTime = HUD->GetWorld()->GetTimeSeconds() + Seconds;
	}
}

void AIronMarchHUD::DrawHUD()
{
	Super::DrawHUD();

	const AKadeCharacter* Kade = Cast<AKadeCharacter>(GetOwningPawn());
	if (!Kade || !Canvas)
	{
		return;
	}

	DrawStatus(Kade);

	// --- Aim line: a short line from the muzzle along the 8-way aim ---
	if (!Kade->IsDead() && !Kade->GetActiveWorkbench())
	{
		const FVector Start = Project(Kade->GetMuzzleLocation(), false);
		const FVector End = Project(Kade->GetMuzzleLocation() + Kade->GetAimDirection() * 220.f, false);
		DrawLine(Start.X, Start.Y, End.X, End.Y, FLinearColor(1.f, 0.9f, 0.2f, 0.6f), 2.f);
		DrawRect(FLinearColor(1.f, 0.9f, 0.2f, 0.9f), End.X - 4.f, End.Y - 4.f, 8.f, 8.f);
	}

	// --- Messages in the middle of the screen ---
	if (Kade->IsDead())
	{
		DrawCenteredText(TEXT("K.I.A."), Canvas->ClipY * 0.4f, FLinearColor(0.9f, 0.1f, 0.1f), 4.f);
	}
	else if (GetWorld()->GetTimeSeconds() < ToastEndTime)
	{
		DrawCenteredText(ToastText, Canvas->ClipY * 0.22f, HudYellow, 2.5f);
	}

	if (Kade->IsArenaLocked())
	{
		DrawCenteredText(TEXT("<<  CLEAR THE AREA  >>"), Canvas->ClipY * 0.08f, FLinearColor(1.f, 0.3f, 0.2f), 1.6f);
	}

	// --- Workbench ---
	if (const AWorkbench* Bench = Kade->GetActiveWorkbench())
	{
		DrawWorkbenchMenu(Bench);
	}
	else if (Kade->GetNearbyWorkbench() && !Kade->IsDead())
	{
		DrawCenteredText(TEXT("PRESS  E / (Y)  TO USE THE WORKBENCH"), Canvas->ClipY * 0.75f, FLinearColor::White, 1.5f);
	}
}

void AIronMarchHUD::DrawStatus(const AKadeCharacter* Kade)
{
	UFont* Font = GEngine->GetMediumFont();
	const float Left = 40.f;
	const float Top = 40.f;

	// --- Health bar ---
	const float Percent = Kade->GetHealth()->GetHealthPercent();
	const FLinearColor BarColor = Percent > 0.3f ? FLinearColor(0.2f, 0.85f, 0.25f) : FLinearColor(0.95f, 0.15f, 0.1f);
	DrawRect(HudPanel, Left, Top, 308.f, 28.f);
	DrawRect(BarColor, Left + 4.f, Top + 4.f, 300.f * Percent, 20.f);
	DrawText(TEXT("HEALTH"), FLinearColor::White, Left + 8.f, Top + 5.f, Font);

	// --- Weapon: name, ammo, fitted mods ---
	const UIronWeaponComponent* Weapon = Kade->GetWeapon();
	const UIronWeaponData* Active = Weapon->GetActiveWeapon();
	const FString Name = Active ? Active->DisplayName.ToString().ToUpper() : FString(TEXT("NO WEAPON"));
	FString Ammo;
	if (Weapon->HasHeavy())
	{
		Ammo = FString::Printf(TEXT("%s   %d"), *Name, Weapon->GetAmmo()); // heavy: a countdown, no reloads
	}
	else
	{
		Ammo = Weapon->IsReloading()
			? FString::Printf(TEXT("%s   RELOADING..."), *Name)
			: FString::Printf(TEXT("%s   %d / %d"), *Name, Weapon->GetAmmo(), Weapon->GetMagazineSize());
	}
	DrawText(Ammo, Weapon->HasHeavy() ? FLinearColor(1.f, 0.6f, 0.1f) : FLinearColor::White, Left, Top + 40.f, Font, 1.2f);

	FString Mods;
	for (const UIronWeaponMod* Mod : { Weapon->GetFittedMod(EIronModSlot::Barrel), Weapon->GetFittedMod(EIronModSlot::Magazine) })
	{
		if (Mod)
		{
			Mods += (Mods.IsEmpty() ? TEXT("+ ") : TEXT("   + ")) + Mod->DisplayName.ToString();
		}
	}
	float Y = Top + 68.f;
	if (!Mods.IsEmpty() && !Weapon->HasHeavy())
	{
		DrawText(Mods, FLinearColor(0.7f, 0.8f, 1.f), Left, Y, Font, 1.f);
		Y += 24.f;
	}

	DrawText(FString::Printf(TEXT("GRENADES   %d"), Kade->GetGrenades()), FLinearColor::White, Left, Y, Font, 1.2f);
	DrawText(FString::Printf(TEXT("SCRAP   %d"), Kade->GetScrap()), FLinearColor(0.95f, 0.65f, 0.1f), Left, Y + 28.f, Font, 1.2f);
}

void AIronMarchHUD::DrawWorkbenchMenu(const AWorkbench* Bench)
{
	UFont* Font = GEngine->GetMediumFont();
	TArray<FIronBenchRow> Rows;
	Bench->GetMenuRows(Rows);

	const float Width = 760.f;
	const float RowHeight = 64.f;
	const float Height = 110.f + Rows.Num() * RowHeight + 50.f;
	// Top-right, so Kade and the bench stay visible while you shop.
	const float Left = Canvas->ClipX - Width - 40.f;
	const float Top = 40.f;

	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.8f), Left, Top, Width, Height);
	DrawText(TEXT("FIELD WORKBENCH"), HudYellow, Left + 30.f, Top + 20.f, Font, 1.6f);
	DrawText(FString::Printf(TEXT("SCRAP  %d"), Bench->GetScrap()), FLinearColor(0.95f, 0.65f, 0.1f), Left + Width - 190.f, Top + 26.f, Font, 1.3f);

	float Y = Top + 90.f;
	for (const FIronBenchRow& Row : Rows)
	{
		if (Row.bSelected)
		{
			DrawRect(FLinearColor(1.f, 0.85f, 0.2f, 0.18f), Left + 14.f, Y - 6.f, Width - 28.f, RowHeight - 6.f);
		}
		const FLinearColor TextColor = Row.bSelected ? HudYellow : FLinearColor(0.85f, 0.85f, 0.85f);
		DrawText(Row.Label, TextColor, Left + 30.f, Y, Font, 1.2f);
		DrawText(Row.Value, TextColor, Left + 200.f, Y, Font, 1.2f);
		DrawText(Row.Status, FLinearColor(0.6f, 0.9f, 0.6f), Left + 470.f, Y + 2.f, Font, 1.f);
		if (!Row.Detail.IsEmpty())
		{
			DrawText(Row.Detail, FLinearColor(0.6f, 0.6f, 0.6f), Left + 200.f, Y + 26.f, Font, 0.9f);
		}
		Y += RowHeight;
	}

	DrawText(Bench->GetLastResult(), HudYellow, Left + 30.f, Y + 4.f, Font, 1.1f);
	DrawText(TEXT("UP/DOWN pick   LEFT/RIGHT browse   JUMP buy/fit   E or CROUCH leave"),
		FLinearColor(0.55f, 0.55f, 0.55f), Left + 30.f, Top + Height - 30.f, Font, 0.9f);
}

void AIronMarchHUD::DrawCenteredText(const FString& Text, float Y, const FLinearColor& Color, float Scale)
{
	UFont* Font = GEngine->GetLargeFont();
	float Width = 0.f;
	float Height = 0.f;
	GetTextSize(Text, Width, Height, Font, Scale);
	DrawText(Text, Color, (Canvas->ClipX - Width) * 0.5f, Y, Font, Scale);
}
