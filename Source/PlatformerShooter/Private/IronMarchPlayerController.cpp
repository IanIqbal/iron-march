// Iron March - player controller.

#include "IronMarchPlayerController.h"

#include "InputCoreTypes.h"

AIronMarchPlayerController::AIronMarchPlayerController()
{
	bShowMouseCursor = true;
	DefaultMouseCursor = EMouseCursor::Crosshairs;
}

void AIronMarchPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);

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

	// Hide the crosshair cursor when playing on a controller.
	bShowMouseCursor = bUsingMouseAim;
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
