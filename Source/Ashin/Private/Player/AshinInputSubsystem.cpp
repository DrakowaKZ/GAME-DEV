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

	const auto AddAction = [this](const TCHAR* Name, EInputActionValueType Type = EInputActionValueType::Boolean)
	{
		UInputAction* Action = NewObject<UInputAction>(this, Name);
		Action->ValueType = Type;
		return Action;
	};
	Move = AddAction(TEXT("IA_Move"), EInputActionValueType::Axis1D);
	// Summing makes A and D cancel out when both are held.
	Move->AccumulationBehavior = EInputActionAccumulationBehavior::Cumulative;
	Jump = AddAction(TEXT("IA_Jump"));
	Interact = AddAction(TEXT("IA_Interact"));
	Staff = AddAction(TEXT("IA_Staff"));
	Sling = AddAction(TEXT("IA_Sling"));
	Roll = AddAction(TEXT("IA_Roll"));
	TrailEcho = AddAction(TEXT("IA_TrailEcho"));
	LookAhead = AddAction(TEXT("IA_LookAhead"));
	Journal = AddAction(TEXT("IA_Journal"));
	Pause = AddAction(TEXT("IA_Pause"));
	// The same button that opens the pause closes it.
	Journal->bTriggerWhenPaused = true;
	Pause->bTriggerWhenPaused = true;

	MapKeys(FAshinKeyBindings());
}

void UAshinInputActions::MapKeys(const FAshinKeyBindings& Bindings)
{
	Gameplay->UnmapAll();

	// The chosen key comes first: prompts show the first key of a device.
	const auto MapMove = [this](std::initializer_list<FKey> Keys, bool bLeft)
	{
		for (const FKey& Key : Keys)
		{
			FEnhancedActionKeyMapping& Mapping = Gameplay->MapKey(Move, Key);
			if (bLeft)
			{
				Mapping.Modifiers.Add(NewObject<UInputModifierNegate>(Gameplay));
			}
		}
	};
	MapMove({ Bindings.Find(TEXT("MoveRight"), false), EKeys::Right, EKeys::Gamepad_DPad_Right }, /*bLeft=*/false);
	MapMove({ Bindings.Find(TEXT("MoveLeft"), false), EKeys::Left, EKeys::Gamepad_DPad_Left }, /*bLeft=*/true);
	UInputModifierDeadZone* DeadZone = NewObject<UInputModifierDeadZone>(Gameplay);
	DeadZone->LowerThreshold = StickDeadZone;
	Gameplay->MapKey(Move, EKeys::Gamepad_LeftX).Modifiers.Add(DeadZone);

	struct FButton
	{
		const TCHAR* Id;
		const UInputAction* Action;
	};
	const FButton Buttons[] = {
		{ TEXT("Jump"), Jump }, { TEXT("Interact"), Interact }, { TEXT("Staff"), Staff }, { TEXT("Sling"), Sling },
		{ TEXT("Roll"), Roll }, { TEXT("TrailEcho"), TrailEcho }, { TEXT("LookAhead"), LookAhead },
		{ TEXT("Journal"), Journal }, { TEXT("Pause"), Pause },
	};
	for (const FButton& Button : Buttons)
	{
		Gameplay->MapKey(Button.Action, Bindings.Find(Button.Id, /*bGamepad=*/false));
		Gameplay->MapKey(Button.Action, Bindings.Find(Button.Id, /*bGamepad=*/true));
	}
}

void UAshinInputSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Actions = NewObject<UAshinInputActions>(this);
	Actions->Build();
	Bindings.Load(ChangedKeys);
	Actions->MapKeys(Bindings);
}

void UAshinInputSubsystem::SetKey(FName Id, const FKey& Key)
{
	Bindings.Assign(Id, Key);
	KeepKeys();
}

void UAshinInputSubsystem::ResetKeys(bool bGamepad)
{
	Bindings.Reset(bGamepad);
	KeepKeys();
}

void UAshinInputSubsystem::KeepKeys()
{
	ChangedKeys = Bindings.Save();
	SaveConfig();
	Actions->MapKeys(Bindings);
	if (UEnhancedInputLocalPlayerSubsystem* Input = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		Input->RequestRebuildControlMappings();
	}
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
