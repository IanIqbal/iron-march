// Iron March - HUD.

#include "IronMarchHUD.h"

#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "HealthComponent.h"
#include "KadeCharacter.h"

void AIronMarchHUD::DrawHUD()
{
	Super::DrawHUD();

	const AKadeCharacter* Kade = Cast<AKadeCharacter>(GetOwningPawn());
	if (!Kade || !Canvas)
	{
		return;
	}

	UFont* Font = GEngine->GetMediumFont();
	const float Left = 40.f;
	const float Top = 40.f;

	// --- Health bar ---
	const float Percent = Kade->GetHealth()->GetHealthPercent();
	const FLinearColor BarColor = Percent > 0.3f ? FLinearColor(0.2f, 0.85f, 0.25f) : FLinearColor(0.95f, 0.15f, 0.1f);
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.6f), Left, Top, 308.f, 28.f);
	DrawRect(BarColor, Left + 4.f, Top + 4.f, 300.f * Percent, 20.f);
	DrawText(TEXT("HEALTH"), FLinearColor::White, Left + 8.f, Top + 5.f, Font);

	// --- Ammo and grenades ---
	const FString Ammo = Kade->IsReloading()
		? FString(TEXT("RIFLE   RELOADING..."))
		: FString::Printf(TEXT("RIFLE   %d / %d"), Kade->GetAmmoInMagazine(), Kade->GetMagazineSize());
	DrawText(Ammo, FLinearColor::White, Left, Top + 40.f, Font, 1.2f);
	DrawText(FString::Printf(TEXT("GRENADES   %d"), Kade->GetGrenades()), FLinearColor::White, Left, Top + 68.f, Font, 1.2f);

	// --- Aim line: a short line from the muzzle along the 8-way aim ---
	if (!Kade->IsDead())
	{
		const FVector Start = Project(Kade->GetMuzzleLocation(), false);
		const FVector End = Project(Kade->GetMuzzleLocation() + Kade->GetAimDirection() * 220.f, false);
		DrawLine(Start.X, Start.Y, End.X, End.Y, FLinearColor(1.f, 0.9f, 0.2f, 0.6f), 2.f);
		DrawRect(FLinearColor(1.f, 0.9f, 0.2f, 0.9f), End.X - 4.f, End.Y - 4.f, 8.f, 8.f);
	}
	else
	{
		DrawCenteredText(TEXT("K.I.A."), Canvas->ClipY * 0.4f, FLinearColor(0.9f, 0.1f, 0.1f), 4.f);
	}
}

void AIronMarchHUD::DrawCenteredText(const FString& Text, float Y, const FLinearColor& Color, float Scale)
{
	UFont* Font = GEngine->GetLargeFont();
	float Width = 0.f;
	float Height = 0.f;
	GetTextSize(Text, Width, Height, Font, Scale);
	DrawText(Text, Color, (Canvas->ClipX - Width) * 0.5f, Y, Font, Scale);
}
