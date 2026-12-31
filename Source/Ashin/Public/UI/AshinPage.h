#pragma once

#include "Blueprint/UserWidget.h"
#include "CoreMinimal.h"
#include "AshinPage.generated.h"

/** Base of full-screen pages opened by UAshinUiSubsystem. Keeps the focus on a button of the page. */
UCLASS(Abstract)
class ASHIN_API UAshinPage : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Turns the input from the game to the page: cursor, keyboard and gamepad. */
	void TakeInput();

protected:
	/** Button that receives the focus. */
	virtual UWidget* GetFocusTarget() const { return nullptr; }

	/**
	 * Takes the input back when the engine gives it to the game viewport under the page.
	 * It does so at the end of a level load, after the start menu has opened.
	 */
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	/** A click beside the buttons must not leave the gamepad without a focused button. */
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
};
