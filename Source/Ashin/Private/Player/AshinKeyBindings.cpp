#include "Player/AshinKeyBindings.h"

namespace AshinKeys
{
	const TCHAR* const Keyboard = TEXT("Keyboard");
	const TCHAR* const Gamepad = TEXT("Gamepad");

	const TArray<FAshinKeyBinding>& Defaults()
	{
		static const TArray<FAshinKeyBinding> Keys = {
			{ TEXT("MoveLeft"), EKeys::A, EKeys::Invalid },
			{ TEXT("MoveRight"), EKeys::D, EKeys::Invalid },
			{ TEXT("Jump"), EKeys::SpaceBar, EKeys::Gamepad_FaceButton_Bottom },
			{ TEXT("Interact"), EKeys::E, EKeys::Gamepad_FaceButton_Left },
			{ TEXT("Staff"), EKeys::F, EKeys::Gamepad_RightShoulder },
			{ TEXT("Sling"), EKeys::R, EKeys::Gamepad_RightTrigger },
			{ TEXT("Roll"), EKeys::LeftShift, EKeys::Gamepad_FaceButton_Right },
			{ TEXT("TrailEcho"), EKeys::T, EKeys::Gamepad_LeftTrigger },
			{ TEXT("LookAhead"), EKeys::Q, EKeys::Gamepad_FaceButton_Top },
			{ TEXT("Journal"), EKeys::J, EKeys::Gamepad_Special_Left },
			{ TEXT("Pause"), EKeys::Escape, EKeys::Gamepad_Special_Right },
		};
		return Keys;
	}
}

FAshinKeyBindings::FAshinKeyBindings()
	: All(AshinKeys::Defaults())
{
}

FKey FAshinKeyBindings::Find(FName Id, bool bGamepad) const
{
	const FAshinKeyBinding* Found = All.FindByPredicate([Id](const FAshinKeyBinding& Each) { return Each.Id == Id; });
	return Found ? Found->Get(bGamepad) : EKeys::Invalid;
}

bool FAshinKeyBindings::CanAssign(const FKey& Key, bool bGamepad)
{
	static const TSet<FKey> Reserved = {
		EKeys::Left, EKeys::Right, EKeys::Up, EKeys::Down,
		EKeys::Gamepad_DPad_Left, EKeys::Gamepad_DPad_Right, EKeys::Gamepad_DPad_Up, EKeys::Gamepad_DPad_Down,
		EKeys::Gamepad_LeftStick_Up, EKeys::Gamepad_LeftStick_Down, EKeys::Gamepad_LeftStick_Left, EKeys::Gamepad_LeftStick_Right,
		EKeys::Gamepad_RightStick_Up, EKeys::Gamepad_RightStick_Down, EKeys::Gamepad_RightStick_Left, EKeys::Gamepad_RightStick_Right,
		// The Windows key leaves the game.
		EKeys::LeftCommand, EKeys::RightCommand,
	};
	return Key.IsValid() && Key.IsDigital() && Key.IsGamepadKey() == bGamepad
		&& !Key.IsMouseButton() && !Key.IsTouch() && !Key.IsGesture() && !Reserved.Contains(Key);
}

FName FAshinKeyBindings::FindOwner(const FKey& Key) const
{
	const FAshinKeyBinding* Found = Key.IsValid()
		? All.FindByPredicate([&Key](const FAshinKeyBinding& Each) { return Each.Keyboard == Key || Each.Gamepad == Key; })
		: nullptr;
	return Found ? Found->Id : NAME_None;
}

void FAshinKeyBindings::Assign(FName Id, const FKey& Key)
{
	const bool bGamepad = Key.IsGamepadKey();
	FAshinKeyBinding* Target = All.FindByPredicate([Id](const FAshinKeyBinding& Each) { return Each.Id == Id; });
	if (!Target || !Target->Get(bGamepad).IsValid() || !CanAssign(Key, bGamepad))
	{
		return;
	}
	const FKey Former = Target->Get(bGamepad);
	const FName Owner = FindOwner(Key);
	if (FAshinKeyBinding* Other = All.FindByPredicate([Owner](const FAshinKeyBinding& Each) { return Each.Id == Owner; }))
	{
		Other->Get(bGamepad) = Former;
	}
	Target->Get(bGamepad) = Key;
}

void FAshinKeyBindings::Reset(bool bGamepad)
{
	for (int32 Index = 0; Index < All.Num(); ++Index)
	{
		All[Index].Get(bGamepad) = AshinKeys::Defaults()[Index].Get(bGamepad);
	}
}

TArray<FString> FAshinKeyBindings::Save() const
{
	TArray<FString> Lines;
	for (int32 Index = 0; Index < All.Num(); ++Index)
	{
		for (const bool bGamepad : { false, true })
		{
			const FKey& Key = All[Index].Get(bGamepad);
			if (Key != AshinKeys::Defaults()[Index].Get(bGamepad))
			{
				Lines.Add(FString::Printf(TEXT("%s %s %s"), *All[Index].Id.ToString(),
					bGamepad ? AshinKeys::Gamepad : AshinKeys::Keyboard, *Key.ToString()));
			}
		}
	}
	return Lines;
}

void FAshinKeyBindings::Load(const TArray<FString>& Lines)
{
	Reset(/*bGamepad=*/false);
	Reset(/*bGamepad=*/true);
	for (const FString& Line : Lines)
	{
		TArray<FString> Parts;
		Line.ParseIntoArrayWS(Parts);
		if (Parts.Num() != 3)
		{
			continue;
		}
		const FName Id(*Parts[0]);
		if (FAshinKeyBinding* Target = All.FindByPredicate([Id](const FAshinKeyBinding& Each) { return Each.Id == Id; }))
		{
			Target->Get(Parts[1] == AshinKeys::Gamepad) = FKey(*Parts[2]);
		}
	}
	for (const bool bGamepad : { false, true })
	{
		if (!IsSound(bGamepad))
		{
			Reset(bGamepad);
		}
	}
}

bool FAshinKeyBindings::IsSound(bool bGamepad) const
{
	TSet<FKey> Used;
	for (int32 Index = 0; Index < All.Num(); ++Index)
	{
		if (!AshinKeys::Defaults()[Index].Get(bGamepad).IsValid())
		{
			if (All[Index].Get(bGamepad).IsValid())
			{
				return false;
			}
			continue;
		}
		bool bRepeated = false;
		Used.Add(All[Index].Get(bGamepad), &bRepeated);
		if (bRepeated || !CanAssign(All[Index].Get(bGamepad), bGamepad))
		{
			return false;
		}
	}
	return true;
}
