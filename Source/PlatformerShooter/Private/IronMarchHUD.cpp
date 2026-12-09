// Iron March - HUD.

#include "IronMarchHUD.h"

#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HealthComponent.h"
#include "IronMarchPlayerController.h"
#include "IronStoryData.h"
#include "IronWeaponComponent.h"
#include "IronWeaponData.h"
#include "KadeCharacter.h"
#include "Kismet/GameplayStatics.h"
#include "TankBoss.h"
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
	if (!Canvas)
	{
		return;
	}

	// Full-screen menus replace everything else.
	const AIronMarchPlayerController* PC = Cast<AIronMarchPlayerController>(PlayerOwner);
	const EIronScreen Screen = PC ? PC->GetScreen() : EIronScreen::None;
	if (Screen == EIronScreen::MainMenu)
	{
		DrawMainMenu(PC);
		return;
	}
	if (Screen == EIronScreen::Story)
	{
		DrawStory(PC);
		return;
	}

	// The game itself (only in a stage, where Kade exists).
	if (const AKadeCharacter* Kade = Cast<AKadeCharacter>(GetOwningPawn()))
	{
		DrawGameplay(Kade, Screen != EIronScreen::GameOver);
	}

	// Pause and game over sit on top of the frozen game.
	if (Screen == EIronScreen::Pause)
	{
		DrawOverlayMenu(PC, TEXT("PAUSED"), HudYellow);
	}
	else if (Screen == EIronScreen::GameOver)
	{
		DrawOverlayMenu(PC, TEXT("K.I.A."), FLinearColor(0.9f, 0.1f, 0.1f));
	}
}

void AIronMarchHUD::DrawGameplay(const AKadeCharacter* Kade, bool bShowDeathText)
{
	DrawStatus(Kade);
	DrawBossBar();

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
		if (bShowDeathText)
		{
			DrawCenteredText(TEXT("K.I.A."), Canvas->ClipY * 0.4f, FLinearColor(0.9f, 0.1f, 0.1f), 4.f);
		}
	}
	else if (GetWorld()->GetTimeSeconds() < ToastEndTime)
	{
		DrawCenteredText(ToastText, Canvas->ClipY * 0.22f, HudYellow, 2.5f);
	}

	if (Kade->IsArenaLocked() && !ATankBoss::FindActiveBoss(GetWorld()))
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

void AIronMarchHUD::DrawBossBar()
{
	const ATankBoss* Boss = ATankBoss::FindActiveBoss(GetWorld());
	if (!Boss)
	{
		return;
	}
	// A long bar along the top middle, with a tick at the half way mark (= the phase change).
	const float Width = FMath::Min(Canvas->ClipX * 0.5f, 900.f);
	const float Left = (Canvas->ClipX - Width) * 0.5f;
	const float Top = 46.f;
	DrawCenteredText(Boss->BossName, Top - 34.f, FLinearColor(1.f, 0.35f, 0.2f), 1.2f);
	DrawRect(HudPanel, Left - 4.f, Top - 4.f, Width + 8.f, 26.f);
	DrawRect(FLinearColor(0.85f, 0.15f, 0.1f), Left, Top, Width * Boss->GetBossHealthPercent(), 18.f);
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.9f), Left + Width * 0.5f - 1.f, Top, 2.f, 18.f);
}

// =============================================================================
// Menu screens
// =============================================================================

void AIronMarchHUD::DrawMainMenu(const AIronMarchPlayerController* PC)
{
	// Near-black backdrop with one slow, faint "searchlight" sweeping across, so the title isn't on flat black.
	// (Canvas colours are linear, so small values are already quite bright on screen.)
	DrawRect(FLinearColor(0.004f, 0.004f, 0.005f), 0.f, 0.f, Canvas->ClipX, Canvas->ClipY);
	const float Sweep = FMath::Fmod(GetWorld()->GetRealTimeSeconds() * 0.08f, 1.f);
	const float BeamWidth = Canvas->ClipX * 0.25f;
	DrawRect(FLinearColor(1.f, 0.85f, 0.5f, 0.025f), Sweep * (Canvas->ClipX + BeamWidth) - BeamWidth, 0.f, BeamWidth, Canvas->ClipY);
	DrawRect(FLinearColor(0.55f, 0.08f, 0.05f), 0.f, Canvas->ClipY * 0.42f, Canvas->ClipX, 4.f);

	DrawCenteredText(TEXT("IRON  MARCH"), Canvas->ClipY * 0.2f, HudYellow, 5.f);
	DrawCenteredText(TEXT("THREE DAYS.  ONE SOLDIER.  ELEVEN DOG TAGS."), Canvas->ClipY * 0.34f, FLinearColor(0.75f, 0.75f, 0.75f), 1.3f);

	DrawMenuOptions(PC, Canvas->ClipY * 0.5f);
	DrawCenteredText(TEXT("UP / DOWN  choose      ENTER / (A)  select"), Canvas->ClipY * 0.9f, FLinearColor(0.45f, 0.45f, 0.45f), 1.f);
}

void AIronMarchHUD::DrawStory(const AIronMarchPlayerController* PC)
{
	DrawRect(FLinearColor::Black, 0.f, 0.f, Canvas->ClipX, Canvas->ClipY);
	const FIronStoryPanel* Panel = PC->GetStoryPanel();
	if (!Panel)
	{
		return;
	}

	// The comic panel: a framed picture in the upper part of the screen.
	const float Width = FMath::Min(Canvas->ClipX * 0.8f, Canvas->ClipY * 1.35f);
	const float Height = Width * 0.48f;
	const float Left = (Canvas->ClipX - Width) * 0.5f;
	const float Top = Canvas->ClipY * 0.07f;
	DrawRect(FLinearColor(0.92f, 0.9f, 0.85f), Left - 8.f, Top - 8.f, Width + 16.f, Height + 16.f); // white comic border
	if (Panel->Image)
	{
		DrawTexture(Panel->Image, Left, Top, Width, Height, 0.f, 0.f, 1.f, 1.f);
	}
	else
	{
		// No art yet: a flat colour panel with a darker lower band, and the title written on it.
		DrawRect(Panel->Tint, Left, Top, Width, Height);
		DrawRect(Panel->Tint * 0.5f, Left, Top + Height * 0.7f, Width, Height * 0.3f);
	}
	if (!Panel->Title.IsEmpty())
	{
		// The title in a caption box at the panel's top-left corner, comic style.
		UFont* Font = GEngine->GetLargeFont();
		const FString Title = Panel->Title.ToString();
		float TextW = 0.f, TextH = 0.f;
		GetTextSize(Title, TextW, TextH, Font, 1.6f);
		DrawRect(HudYellow, Left + 20.f, Top + 20.f, TextW + 30.f, TextH + 16.f);
		DrawText(Title, FLinearColor::Black, Left + 35.f, Top + 28.f, Font, 1.6f);
	}

	// The caption types itself out, line by line.
	const FString Caption = Panel->Caption.ToString();
	int32 CharsLeft = FMath::FloorToInt(PC->GetStoryPanelTime() * AIronMarchPlayerController::StoryCharsPerSecond);
	TArray<FString> Lines;
	Caption.ParseIntoArrayLines(Lines, false);
	float Y = Top + Height + 50.f;
	for (const FString& Line : Lines)
	{
		if (CharsLeft <= 0)
		{
			break;
		}
		DrawCenteredText(Line.Left(CharsLeft), Y, FLinearColor(0.92f, 0.92f, 0.88f), 1.4f);
		CharsLeft -= Line.Len() + 1; // +1 for the line break
		Y += 40.f;
	}

	// Page count and controls.
	UFont* Small = GEngine->GetMediumFont();
	DrawText(FString::Printf(TEXT("%d / %d"), PC->GetStoryPanelIndex() + 1, PC->GetStoryPanelCount()),
		FLinearColor(0.5f, 0.5f, 0.5f), 40.f, Canvas->ClipY - 50.f, Small, 1.1f);
	const FString Hint = TEXT("ENTER / (A)  next      BACKSPACE / (B)  skip");
	float HintW = 0.f, HintH = 0.f;
	GetTextSize(Hint, HintW, HintH, Small, 1.1f);
	DrawText(Hint, FLinearColor(0.5f, 0.5f, 0.5f), Canvas->ClipX - HintW - 40.f, Canvas->ClipY - 50.f, Small, 1.1f);
}

void AIronMarchHUD::DrawOverlayMenu(const AIronMarchPlayerController* PC, const FString& Heading, const FLinearColor& HeadingColor)
{
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.6f), 0.f, 0.f, Canvas->ClipX, Canvas->ClipY);
	DrawCenteredText(Heading, Canvas->ClipY * 0.28f, HeadingColor, 4.f);
	DrawMenuOptions(PC, Canvas->ClipY * 0.48f);
}

void AIronMarchHUD::DrawMenuOptions(const AIronMarchPlayerController* PC, float Top)
{
	const TArray<FString>& Options = PC->GetMenuOptions();
	for (int32 i = 0; i < Options.Num(); ++i)
	{
		const bool bSelected = i == PC->GetSelectedOption();
		const FString Text = bSelected ? FString::Printf(TEXT(">  %s  <"), *Options[i]) : Options[i];
		DrawCenteredText(Text, Top + i * 56.f, bSelected ? HudYellow : FLinearColor(0.7f, 0.7f, 0.7f), 1.8f);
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
