#include "Core/DualityInputSetup.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "InputCoreTypes.h"

namespace
{
	UInputAction* MakeAction(UObject* Outer, FName Name, EInputActionValueType Type = EInputActionValueType::Boolean)
	{
		UInputAction* Action = NewObject<UInputAction>(Outer, Name);
		Action->ValueType = Type;
		return Action;
	}

	/** Maps a key that pushes one direction of a 2D axis (used for WASD). */
	void MapDirectionKey(UInputMappingContext* Context, UInputAction* Action, const FKey& Key, bool bIsVertical, bool bIsNegative)
	{
		FEnhancedActionKeyMapping& Mapping = Context->MapKey(Action, Key);
		if (bIsVertical)
		{
			UInputModifierSwizzleAxis* Swizzle = NewObject<UInputModifierSwizzleAxis>(Context);
			Swizzle->Order = EInputAxisSwizzle::YXZ;
			Mapping.Modifiers.Add(Swizzle);
		}
		if (bIsNegative)
		{
			Mapping.Modifiers.Add(NewObject<UInputModifierNegate>(Context));
		}
	}

	void MapStick(UInputMappingContext* Context, UInputAction* Action, const FKey& Key)
	{
		FEnhancedActionKeyMapping& Mapping = Context->MapKey(Action, Key);
		Mapping.Modifiers.Add(NewObject<UInputModifierDeadZone>(Context));
	}
}

void FDualityInputActions::Create(UObject* Outer)
{
	Context = NewObject<UInputMappingContext>(Outer, TEXT("IMC_Duality"));

	Move          = MakeAction(Outer, TEXT("IA_Move"), EInputActionValueType::Axis2D);
	Look          = MakeAction(Outer, TEXT("IA_Look"), EInputActionValueType::Axis2D);
	Jump          = MakeAction(Outer, TEXT("IA_Jump"));
	LightAttack   = MakeAction(Outer, TEXT("IA_LightAttack"));
	HeavyAttack   = MakeAction(Outer, TEXT("IA_HeavyAttack"));
	Magic         = MakeAction(Outer, TEXT("IA_Magic"));
	Dodge         = MakeAction(Outer, TEXT("IA_Dodge"));
	Block         = MakeAction(Outer, TEXT("IA_Block"));
	LockOn        = MakeAction(Outer, TEXT("IA_LockOn"));
	CharacterMenu = MakeAction(Outer, TEXT("IA_CharacterMenu"));
	CharacterMenu->bTriggerWhenPaused = true; // So it can also close the menu while the game is paused.

	// ---------- Movement ----------
	MapStick(Context, Move, EKeys::Gamepad_Left2D);
	MapDirectionKey(Context, Move, EKeys::W, true, false);
	MapDirectionKey(Context, Move, EKeys::S, true, true);
	MapDirectionKey(Context, Move, EKeys::A, false, true);
	MapDirectionKey(Context, Move, EKeys::D, false, false);

	// ---------- Camera ----------
	MapStick(Context, Look, EKeys::Gamepad_Right2D);
	{
		FEnhancedActionKeyMapping& Mouse = Context->MapKey(Look, EKeys::Mouse2D);
		UInputModifierNegate* InvertY = NewObject<UInputModifierNegate>(Context);
		InvertY->bX = false;
		InvertY->bZ = false;
		Mouse.Modifiers.Add(InvertY);
	}

	// ---------- Buttons:            PlayStation                          Keyboard / Mouse ----------
	Context->MapKey(Jump,          EKeys::Gamepad_FaceButton_Bottom);  Context->MapKey(Jump,          EKeys::SpaceBar);          // X
	Context->MapKey(LightAttack,   EKeys::Gamepad_FaceButton_Left);    Context->MapKey(LightAttack,   EKeys::LeftMouseButton);   // Square
	Context->MapKey(HeavyAttack,   EKeys::Gamepad_FaceButton_Top);     Context->MapKey(HeavyAttack,   EKeys::RightMouseButton);  // Triangle
	Context->MapKey(Magic,         EKeys::Gamepad_FaceButton_Right);   Context->MapKey(Magic,         EKeys::E);                 // Circle
	Context->MapKey(Dodge,         EKeys::Gamepad_RightShoulder);      Context->MapKey(Dodge,         EKeys::LeftShift);         // R1
	Context->MapKey(Block,         EKeys::Gamepad_LeftShoulder);       Context->MapKey(Block,         EKeys::Q);                 // L1
	Context->MapKey(LockOn,        EKeys::Gamepad_RightThumbstick);    Context->MapKey(LockOn,        EKeys::MiddleMouseButton); // R3
	Context->MapKey(CharacterMenu, EKeys::Gamepad_Special_Right);      Context->MapKey(CharacterMenu, EKeys::C);                 // Options
}
