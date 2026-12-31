#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "AshinControlsMenu.generated.h"

/**
 * Pages of the settings where the player changes the keys of one device.
 * Spec: section 4, "Ввод": a conflict shows how to solve it before anything changes.
 */
UCLASS()
class ASHIN_API UAshinControlsMenu : public ULocalPlayerSubsystem
{
	GENERATED_BODY()

public:
	/** Lists the actions with their keys. Leaving the list calls Return. */
	void ShowKeys(bool bGamepad, TFunction<void()> Return, int32 FocusedItem = 0);

	/** Page for a key that already has an action. */
	void ShowConflict(FName Id, const FKey& Key);

private:
	/** Returns to the line of this action. */
	void ShowList(FName Id);

	/** Waits for the new key. */
	void AskKey(FName Id);
	void HandleKey(FName Id, const FKey& Key);

	/** Device and way out of the open list. */
	bool bGamepadList = false;
	TFunction<void()> ReturnTo;
};
