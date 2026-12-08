// Iron March - input setup.

#include "IronMarchInput.h"

#include "InputAction.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"

UInputAction* UIronMarchInput::MakeAction(FName Name, bool bIs2D)
{
	UInputAction* Action = NewObject<UInputAction>(this, Name);
	Action->ValueType = bIs2D ? EInputActionValueType::Axis2D : EInputActionValueType::Boolean;
	return Action;
}

void UIronMarchInput::Build()
{
	Move    = MakeAction(TEXT("IA_Move"), true);
	Aim     = MakeAction(TEXT("IA_Aim"), true);
	Jump    = MakeAction(TEXT("IA_Jump"), false);
	Crouch  = MakeAction(TEXT("IA_Crouch"), false);
	Fire    = MakeAction(TEXT("IA_Fire"), false);
	Grenade = MakeAction(TEXT("IA_Grenade"), false);
	Reload  = MakeAction(TEXT("IA_Reload"), false);
	AimLock = MakeAction(TEXT("IA_AimLock"), false);

	Context = NewObject<UInputMappingContext>(this, TEXT("IMC_IronMarch"));

	// --- Move (2D) -------------------------------------------------------
	// A key gives 1.0 on the X axis. "Negate" flips it to -1, "Swizzle" moves it to the Y axis.
	Context->MapKey(Move, EKeys::D);
	Context->MapKey(Move, EKeys::A).Modifiers.Add(NewObject<UInputModifierNegate>(this));
	Context->MapKey(Move, EKeys::W).Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(this));
	{
		FEnhancedActionKeyMapping& Down = Context->MapKey(Move, EKeys::S);
		Down.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(this));
		Down.Modifiers.Add(NewObject<UInputModifierNegate>(this));
	}
	Context->MapKey(Move, EKeys::Gamepad_Left2D).Modifiers.Add(NewObject<UInputModifierDeadZone>(this));

	// --- Aim (2D, controller only; the mouse is handled by the player controller) ---
	Context->MapKey(Aim, EKeys::Gamepad_Right2D).Modifiers.Add(NewObject<UInputModifierDeadZone>(this));

	// --- Buttons ---------------------------------------------------------
	Context->MapKey(Jump, EKeys::SpaceBar);
	Context->MapKey(Jump, EKeys::Gamepad_FaceButton_Bottom);

	Context->MapKey(Crouch, EKeys::C);
	Context->MapKey(Crouch, EKeys::LeftControl);
	Context->MapKey(Crouch, EKeys::Gamepad_FaceButton_Right);

	Context->MapKey(Fire, EKeys::LeftMouseButton);
	Context->MapKey(Fire, EKeys::J);
	Context->MapKey(Fire, EKeys::Gamepad_RightTrigger);

	Context->MapKey(Grenade, EKeys::G);
	Context->MapKey(Grenade, EKeys::RightMouseButton);
	Context->MapKey(Grenade, EKeys::Gamepad_RightShoulder);

	Context->MapKey(Reload, EKeys::R);
	Context->MapKey(Reload, EKeys::Gamepad_FaceButton_Left);

	Context->MapKey(AimLock, EKeys::LeftShift);
	Context->MapKey(AimLock, EKeys::Gamepad_LeftTrigger);
}
