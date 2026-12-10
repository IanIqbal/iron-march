// Iron March - player controller: mouse/controller detection, plus every menu screen
// (main menu, story panels, pause, game over). The HUD draws whatever screen is open here.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "IronMarchPlayerController.generated.h"

class UInputAction;
class UInputMappingContext;
class UIronStoryData;
struct FIronStoryPanel;

/** Which full-screen menu is showing. None = normal gameplay. */
UENUM()
enum class EIronScreen : uint8
{
	None,
	MainMenu,
	Story,
	Pause,
	GameOver
};

UCLASS()
class PLATFORMERSHOOTER_API AIronMarchPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AIronMarchPlayerController();

	virtual void PlayerTick(float DeltaTime) override;

	/** True after the mouse moves, false after the controller sticks or buttons are used. */
	bool IsUsingMouseAim() const { return bUsingMouseAim; }

	/**
	 * Direction from Origin to the mouse cursor, on the play plane (Y = Origin.Y).
	 * Returns false if the cursor can't be found (e.g. it is outside the game window).
	 */
	bool GetMouseAimDirection(const FVector& Origin, FVector& OutDirection) const;

	// --- Screens --------------------------------------------------------------
	void ShowScreen(EIronScreen Screen);
	EIronScreen GetScreen() const { return Screen; }

	/** Called by the game mode a moment after Kade dies. */
	void ShowGameOver() { ShowScreen(EIronScreen::GameOver); }

	/** The choices on the current menu, top to bottom, and which one is highlighted. */
	const TArray<FString>& GetMenuOptions() const { return MenuOptions; }
	int32 GetSelectedOption() const { return SelectedOption; }

	/** Story screen: the panel showing now, and how long it has been up (for the typewriter text). */
	const FIronStoryPanel* GetStoryPanel() const;
	float GetStoryPanelTime() const { return StoryPanelTime; }
	int32 GetStoryPanelIndex() const { return StoryPanelIndex; }
	int32 GetStoryPanelCount() const;

	/** Characters per second for the story captions' typewriter effect (the HUD uses it too). */
	static constexpr float StoryCharsPerSecond = 45.f;

	// --- Menu input (Enhanced Input assets in /Game/IronMarch/Input) -----------
	// These actions have "Trigger when Paused" ticked, so they still work in the pause menu.

	/** Added while a menu is open. Maps arrows / D-pad / Enter / Backspace / face buttons. */
	UPROPERTY(EditDefaultsOnly, Category = "Iron March|Input")
	TObjectPtr<UInputMappingContext> MenuMapping;

	UPROPERTY(EditDefaultsOnly, Category = "Iron March|Input")
	TObjectPtr<UInputAction> MenuUpAction;

	UPROPERTY(EditDefaultsOnly, Category = "Iron March|Input")
	TObjectPtr<UInputAction> MenuDownAction;

	UPROPERTY(EditDefaultsOnly, Category = "Iron March|Input")
	TObjectPtr<UInputAction> MenuConfirmAction;

	UPROPERTY(EditDefaultsOnly, Category = "Iron March|Input")
	TObjectPtr<UInputAction> MenuBackAction;

	/** Esc / P / Start. Mapped in the gameplay context (IMC_IronMarch), so it only works while playing. */
	UPROPERTY(EditDefaultsOnly, Category = "Iron March|Input")
	TObjectPtr<UInputAction> PauseAction;

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

private:
	void OnMenuUp();
	void OnMenuDown();
	void OnMenuConfirm();
	void OnMenuBack();
	void OnPausePressed();

	/** Does whatever the highlighted option says. */
	void ActivateOption(const FString& Option);
	void NextStoryPanel();

	bool bUsingMouseAim = true;

	EIronScreen Screen = EIronScreen::None;
	TArray<FString> MenuOptions;
	int32 SelectedOption = 0;

	UPROPERTY()
	TObjectPtr<UIronStoryData> Story;
	int32 StoryPanelIndex = 0;
	float StoryPanelTime = 0.f;
};
