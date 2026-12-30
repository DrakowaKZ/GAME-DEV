#pragma once

#include "Blueprint/UserWidget.h"
#include "CoreMinimal.h"
#include "AshinActMapScreen.generated.h"

class UButton;

DECLARE_MULTICAST_DELEGATE(FAshinOnMapClosed);

/**
 * Full-screen map of an act. Before an act it waits for "Начать акт"; opened from the book it
 * only goes back. Texts come from ST_UI.csv by the act name, the picture from
 * /Game/Ashin/UI/Maps/T_Map_<act>. Spec: section 4, "Экраны карт перед актами".
 */
UCLASS()
class ASHIN_API UAshinActMapScreen : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Fills the screen. Call once, before adding it to the viewport. */
	void Setup(const FString& Act, bool bBeforeAct);

	/** Gives the keyboard and the gamepad to the only button. */
	void FocusButton();

	/** "Начать акт" pressed, or "Назад" when opened from the book. */
	FAshinOnMapClosed OnClosed;

protected:
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

private:
	UFUNCTION()
	void HandleClicked();

	UWidget* BuildMap(const FString& Act);

	UPROPERTY()
	TObjectPtr<UButton> Button;

	bool bGoesBack = false;
};
