#pragma once

#include "Blueprint/UserWidget.h"
#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "AshinPage.generated.h"

/** Base of full-screen pages opened by UAshinUiSubsystem. Keeps the focus on a button of the page. */
UCLASS(Abstract)
class ASHIN_API UAshinPage : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Turns the input from the game to the page: cursor, keyboard and gamepad. */
	void TakeInput();

	/** Keys that leave this page and the ones before it at once, such as the journal button. */
	void SetCloseKeys(TArray<FKey> Keys, TFunction<void()> Close);

protected:
	/** Button that receives the focus. */
	virtual UWidget* GetFocusTarget() const { return nullptr; }

	/** What a key does on this page, apart from the buttons. Empty if nothing. */
	virtual TFunction<void()> FindKeyAction(const FKey& Key);

	/**
	 * Keys act on release. If a page closed on the press, a held key would go on repeating into
	 * the game, which takes the repeat for a new press and opens the page again.
	 */
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply NativeOnKeyUp(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

	/**
	 * Takes the input back when the engine gives it to the game viewport under the page.
	 * It does so at the end of a level load, after the start menu has opened.
	 */
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	/** A click beside the buttons must not leave the gamepad without a focused button. */
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

private:
	TArray<FKey> CloseKeys;
	TFunction<void()> CloseAction;

	/** Key pressed on this page and not released yet. */
	FKey PressedKey;
};
