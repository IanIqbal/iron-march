// Iron March - player controller.

#include "IronMarchPlayerController.h"

#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputCoreTypes.h"
#include "IronFrontendGameMode.h"
#include "IronMarchGameInstance.h"
#include "IronStoryData.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"

namespace
{
	// Menu option labels. Kept in one place so ActivateOption and ShowScreen agree.
	const FString OptContinue        = TEXT("CONTINUE");
	const FString OptNewGame         = TEXT("NEW GAME");
	const FString OptQuit            = TEXT("QUIT");
	const FString OptResume          = TEXT("RESUME");
	const FString OptRestart         = TEXT("RESTART FROM CHECKPOINT");
	const FString OptRetry           = TEXT("CONTINUE FROM CHECKPOINT");
	const FString OptMainMenu        = TEXT("QUIT TO MAIN MENU");
}

AIronMarchPlayerController::AIronMarchPlayerController()
{
	bShowMouseCursor = true;
	DefaultMouseCursor = EMouseCursor::Crosshairs;
}

void AIronMarchPlayerController::BeginPlay()
{
	Super::BeginPlay();

	// On the frontend level there is no Kade: open the story (if one is queued) or the main menu.
	if (GetWorld()->GetAuthGameMode<AIronFrontendGameMode>())
	{
		const UIronMarchGameInstance* GameInstance = GetGameInstance<UIronMarchGameInstance>();
		ShowScreen(GameInstance && GameInstance->GetPendingStory() ? EIronScreen::Story : EIronScreen::MainMenu);
	}
}

void AIronMarchPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(InputComponent);
	if (!Input)
	{
		return;
	}
	if (MenuUpAction)      { Input->BindAction(MenuUpAction,      ETriggerEvent::Started, this, &AIronMarchPlayerController::OnMenuUp); }
	if (MenuDownAction)    { Input->BindAction(MenuDownAction,    ETriggerEvent::Started, this, &AIronMarchPlayerController::OnMenuDown); }
	if (MenuConfirmAction) { Input->BindAction(MenuConfirmAction, ETriggerEvent::Started, this, &AIronMarchPlayerController::OnMenuConfirm); }
	if (MenuBackAction)    { Input->BindAction(MenuBackAction,    ETriggerEvent::Started, this, &AIronMarchPlayerController::OnMenuBack); }
	if (PauseAction)       { Input->BindAction(PauseAction,       ETriggerEvent::Started, this, &AIronMarchPlayerController::OnPausePressed); }
}

void AIronMarchPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	StoryPanelTime += DeltaTime;

	// Mouse moved -> aim with the mouse.
	float MouseX = 0.f;
	float MouseY = 0.f;
	GetInputMouseDelta(MouseX, MouseY);
	if (!FMath::IsNearlyZero(MouseX) || !FMath::IsNearlyZero(MouseY))
	{
		bUsingMouseAim = true;
	}

	// A stick pushed well past its dead zone, or a face button / trigger -> aim with the controller.
	const float StickActivity =
		FMath::Abs(GetInputAnalogKeyState(EKeys::Gamepad_LeftX)) + FMath::Abs(GetInputAnalogKeyState(EKeys::Gamepad_LeftY)) +
		FMath::Abs(GetInputAnalogKeyState(EKeys::Gamepad_RightX)) + FMath::Abs(GetInputAnalogKeyState(EKeys::Gamepad_RightY));
	const bool bPadButton =
		IsInputKeyDown(EKeys::Gamepad_FaceButton_Bottom) || IsInputKeyDown(EKeys::Gamepad_RightTrigger) ||
		IsInputKeyDown(EKeys::Gamepad_RightShoulder) || IsInputKeyDown(EKeys::Gamepad_LeftTrigger);
	if (StickActivity > 0.5f || bPadButton)
	{
		bUsingMouseAim = false;
	}

	// Hide the crosshair cursor when playing on a controller, and on full-screen menus.
	bShowMouseCursor = bUsingMouseAim && Screen == EIronScreen::None;
}

bool AIronMarchPlayerController::GetMouseAimDirection(const FVector& Origin, FVector& OutDirection) const
{
	FVector RayStart;
	FVector RayDirection;
	if (!DeprojectMousePositionToWorld(RayStart, RayDirection) || FMath::IsNearlyZero(RayDirection.Y))
	{
		return false;
	}

	// Where does the ray from the camera through the cursor cross the play plane?
	const float Distance = (Origin.Y - RayStart.Y) / RayDirection.Y;
	const FVector CursorOnPlane = RayStart + RayDirection * Distance;

	OutDirection = CursorOnPlane - Origin;
	OutDirection.Y = 0.f;
	return !OutDirection.IsNearlyZero();
}

// =============================================================================
// Screens
// =============================================================================

void AIronMarchPlayerController::ShowScreen(EIronScreen NewScreen)
{
	Screen = NewScreen;
	SelectedOption = 0;
	MenuOptions.Reset();

	const UIronMarchGameInstance* GameInstance = GetGameInstance<UIronMarchGameInstance>();
	switch (Screen)
	{
	case EIronScreen::MainMenu:
		if (GameInstance && GameInstance->HasRunInProgress())
		{
			MenuOptions.Add(OptContinue);
		}
		MenuOptions.Add(OptNewGame);
		MenuOptions.Add(OptQuit);
		break;

	case EIronScreen::Pause:
		MenuOptions = { OptResume, OptRestart, OptMainMenu };
		break;

	case EIronScreen::GameOver:
		MenuOptions = { OptRetry, OptMainMenu };
		break;

	case EIronScreen::Story:
		Story = GameInstance ? GameInstance->GetPendingStory() : nullptr;
		StoryPanelIndex = 0;
		StoryPanelTime = 0.f;
		break;

	case EIronScreen::None:
		break;
	}

	// Only the pause menu freezes the game. The game-over screen lets the world keep moving behind it.
	SetPause(Screen == EIronScreen::Pause);

	// Menu keys only while a menu is open, so Space/Enter don't do two things during play.
	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = GetLocalPlayer() ? ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()) : nullptr)
	{
		if (MenuMapping)
		{
			Subsystem->RemoveMappingContext(MenuMapping);
			if (Screen != EIronScreen::None)
			{
				Subsystem->AddMappingContext(MenuMapping, 10); // high priority: wins over gameplay keys
			}
		}
	}
}

const FIronStoryPanel* AIronMarchPlayerController::GetStoryPanel() const
{
	return (Story && Story->Panels.IsValidIndex(StoryPanelIndex)) ? &Story->Panels[StoryPanelIndex] : nullptr;
}

int32 AIronMarchPlayerController::GetStoryPanelCount() const
{
	return Story ? Story->Panels.Num() : 0;
}

// =============================================================================
// Menu input
// =============================================================================

void AIronMarchPlayerController::OnMenuUp()
{
	if (MenuOptions.Num() > 0)
	{
		SelectedOption = (SelectedOption - 1 + MenuOptions.Num()) % MenuOptions.Num();
	}
}

void AIronMarchPlayerController::OnMenuDown()
{
	if (MenuOptions.Num() > 0)
	{
		SelectedOption = (SelectedOption + 1) % MenuOptions.Num();
	}
}

void AIronMarchPlayerController::OnMenuConfirm()
{
	if (Screen == EIronScreen::Story)
	{
		NextStoryPanel();
	}
	else if (MenuOptions.IsValidIndex(SelectedOption))
	{
		ActivateOption(MenuOptions[SelectedOption]);
	}
}

void AIronMarchPlayerController::OnMenuBack()
{
	if (Screen == EIronScreen::Story)
	{
		// Skip the rest of the panels.
		if (UIronMarchGameInstance* GameInstance = GetGameInstance<UIronMarchGameInstance>())
		{
			GameInstance->FinishStory(this);
		}
	}
	else if (Screen == EIronScreen::Pause)
	{
		ShowScreen(EIronScreen::None);
	}
}

void AIronMarchPlayerController::OnPausePressed()
{
	// Pause only during play (not on the frontend, not once Kade is down).
	if (Screen == EIronScreen::None && GetPawn())
	{
		ShowScreen(EIronScreen::Pause);
	}
	else if (Screen == EIronScreen::Pause)
	{
		ShowScreen(EIronScreen::None);
	}
}

void AIronMarchPlayerController::NextStoryPanel()
{
	// First press finishes the typewriter text; the next press moves on.
	const FIronStoryPanel* Panel = GetStoryPanel();
	const float RevealTime = Panel ? Panel->Caption.ToString().Len() / StoryCharsPerSecond : 0.f;
	if (StoryPanelTime < RevealTime)
	{
		StoryPanelTime = RevealTime;
		return;
	}

	++StoryPanelIndex;
	StoryPanelTime = 0.f;
	if (!GetStoryPanel())
	{
		if (UIronMarchGameInstance* GameInstance = GetGameInstance<UIronMarchGameInstance>())
		{
			GameInstance->FinishStory(this);
		}
	}
}

void AIronMarchPlayerController::ActivateOption(const FString& Option)
{
	UIronMarchGameInstance* GameInstance = GetGameInstance<UIronMarchGameInstance>();

	if (Option == OptResume)
	{
		ShowScreen(EIronScreen::None);
	}
	else if (Option == OptRestart || Option == OptRetry)
	{
		// Reloading the level respawns Kade at the last checkpoint (see AIronMarchGameMode).
		SetPause(false);
		UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this, true)));
	}
	else if (Option == OptMainMenu && GameInstance)
	{
		SetPause(false);
		GameInstance->OpenFrontend(this);
	}
	else if (Option == OptContinue && GameInstance)
	{
		GameInstance->ContinueRun(this);
	}
	else if (Option == OptNewGame && GameInstance)
	{
		GameInstance->StartNewGame();
		if (GameInstance->GetPendingStory())
		{
			ShowScreen(EIronScreen::Story);
		}
		else
		{
			GameInstance->FinishStory(this);
		}
	}
	else if (Option == OptQuit)
	{
		UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
	}
}
