#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"

/** Keys of one action. Movement has no gamepad key here: the stick and the D-pad always move the hero. */
struct FAshinKeyBinding
{
	/** Jump, MoveLeft and so on. Also names the action in ST_UI.csv: action.Jump. */
	FName Id;
	FKey Keyboard;
	FKey Gamepad;

	const FKey& Get(bool bGamepad) const { return bGamepad ? Gamepad : Keyboard; }
	FKey& Get(bool bGamepad) { return bGamepad ? Gamepad : Keyboard; }
};

/** Keys the player has chosen, for both devices. One key never serves two actions. */
class ASHIN_API FAshinKeyBindings
{
public:
	/** Starts with the keys of the spec's control table. */
	FAshinKeyBindings();

	const TArray<FAshinKeyBinding>& GetAll() const { return All; }

	/** Key of an action, or an invalid key. */
	FKey Find(FName Id, bool bGamepad) const;

	/** False for the other device, the mouse, the sticks, the arrows and the D-pad: they move the hero and the menu focus. */
	static bool CanAssign(const FKey& Key, bool bGamepad);

	/** Action that has this key, or None. */
	FName FindOwner(const FKey& Key) const;

	/** Gives the key to the action. If another action had it, that one gets the former key of this action. */
	void Assign(FName Id, const FKey& Key);

	/** Returns one device to the keys of the spec. */
	void Reset(bool bGamepad);

	/** Keys that differ from the spec, as "Jump Keyboard Enter". */
	TArray<FString> Save() const;

	/** Reads what Save wrote. A device with a broken or repeated key returns to the keys of the spec. */
	void Load(const TArray<FString>& Lines);

private:
	bool IsSound(bool bGamepad) const;

	TArray<FAshinKeyBinding> All;
};
