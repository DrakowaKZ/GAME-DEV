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
	/** Gives the keyboard and the gamepad to the page. */
	void TakeFocus();

protected:
	/** Button that receives the focus. */
	virtual UWidget* GetFocusTarget() const { return nullptr; }

	/** A click beside the buttons must not leave the gamepad without a focused button. */
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
};
