#pragma once

#include "Blueprint/UserWidget.h"
#include "CommonInputTypeEnum.h"
#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "AshinInputPrompt.generated.h"

class UInputAction;
class UTextBlock;

namespace AshinInputPrompt
{
	/** First key of the wanted device, or an invalid key when the action has none there. */
	ASHIN_API FKey ChooseKey(const TArray<FKey>& Keys, bool bGamepad);

	/** Short name for the screen: "RT", "Пробел", "R". */
	ASHIN_API FText KeyLabel(const FKey& Key);
}

/**
 * "RT Праща": the current key of an action and what it does.
 * Follows the device in use and the player's own key assignments.
 */
UCLASS()
class ASHIN_API UAshinInputPrompt : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Sets what to show. */
	void SetAction(const UInputAction* InAction, const FText& InDescription);

	/** Reads the key again. Called by itself when the device or the assignments change. */
	UFUNCTION()
	void Refresh();

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	void HandleInputMethodChanged(ECommonInputType NewType);

	UPROPERTY()
	TObjectPtr<const UInputAction> Action;

	UPROPERTY()
	TObjectPtr<UTextBlock> KeyText;

	UPROPERTY()
	TObjectPtr<UTextBlock> DescriptionText;

	FDelegateHandle InputMethodHandle;
};
