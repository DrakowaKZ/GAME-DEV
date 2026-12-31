#include "Player/AshinInputSubsystem.h"

#include <initializer_list>

#include "Engine/LocalPlayer.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"

namespace
{
	/** Stick travel that is ignored, as a share of the full travel. */
	constexpr float StickDeadZone = 0.25f;
}

void UAshinInputActions::Build()
{
	Gameplay = NewObject<UInputMappingContext>(this, TEXT("IMC_Gameplay"));

	const auto AddAction = [this](const TCHAR* Name, EInputActionValueType Type, std::initializer_list<FKey> Keys)
	{
		UInputAction* Action = NewObject<UInputAction>(this, Name);
		Action->ValueType = Type;
		for (const FKey& Key : Keys)
		{
			Gameplay->MapKey(Action, Key);
		}
		return Action;
	};
	const auto AddButton = [&AddAction](const TCHAR* Name, const FKey& Keyboard, const FKey& Gamepad)
	{
		return AddAction(Name, EInputActionValueType::Boolean, { Keyboard, Gamepad });
	};

	Move = AddAction(TEXT("IA_Move"), EInputActionValueType::Axis1D, { EKeys::D, EKeys::Right, EKeys::Gamepad_DPad_Right });
	// Summing makes A and D cancel out when both are held.
	Move->AccumulationBehavior = EInputActionAccumulationBehavior::Cumulative;
	for (const FKey& Key : { EKeys::A, EKeys::Left, EKeys::Gamepad_DPad_Left })
	{
		Gameplay->MapKey(Move, Key).Modifiers.Add(NewObject<UInputModifierNegate>(Gameplay));
	}
	UInputModifierDeadZone* DeadZone = NewObject<UInputModifierDeadZone>(Gameplay);
	DeadZone->LowerThreshold = StickDeadZone;
	Gameplay->MapKey(Move, EKeys::Gamepad_LeftX).Modifiers.Add(DeadZone);

	Jump = AddButton(TEXT("IA_Jump"), EKeys::SpaceBar, EKeys::Gamepad_FaceButton_Bottom);
	Interact = AddButton(TEXT("IA_Interact"), EKeys::E, EKeys::Gamepad_FaceButton_Left);
	Staff = AddButton(TEXT("IA_Staff"), EKeys::F, EKeys::Gamepad_RightShoulder);
	Sling = AddButton(TEXT("IA_Sling"), EKeys::R, EKeys::Gamepad_RightTrigger);
	Roll = AddButton(TEXT("IA_Roll"), EKeys::LeftShift, EKeys::Gamepad_FaceButton_Right);
	TrailEcho = AddButton(TEXT("IA_TrailEcho"), EKeys::T, EKeys::Gamepad_LeftTrigger);
	LookAhead = AddButton(TEXT("IA_LookAhead"), EKeys::Q, EKeys::Gamepad_FaceButton_Top);
	Journal = AddButton(TEXT("IA_Journal"), EKeys::J, EKeys::Gamepad_Special_Left);
	Pause = AddButton(TEXT("IA_Pause"), EKeys::Escape, EKeys::Gamepad_Special_Right);
	// The same button that opens the pause closes it.
	Journal->bTriggerWhenPaused = true;
	Pause->bTriggerWhenPaused = true;
}

void UAshinInputSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Actions = NewObject<UAshinInputActions>(this);
	Actions->Build();
}

void UAshinInputSubsystem::SetGameplayInputEnabled(bool bEnabled)
{
	UEnhancedInputLocalPlayerSubsystem* Input = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());
	if (!Input || !Actions)
	{
		return;
	}
	if (bEnabled)
	{
		Input->AddMappingContext(Actions->Gameplay, /*Priority=*/0);
	}
	else
	{
		Input->RemoveMappingContext(Actions->Gameplay);
	}
}
