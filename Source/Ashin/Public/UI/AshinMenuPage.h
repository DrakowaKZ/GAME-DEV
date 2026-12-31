#pragma once

#include "Components/Button.h"
#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "UI/AshinPage.h"
#include "AshinMenuPage.generated.h"

class UAshinSoundBank;

/** One line of a menu. */
struct FAshinMenuItem
{
	FText Label;

	/** What the button does. It may close the page. */
	TFunction<void()> Action;
};

/** Everything a menu shows. */
struct FAshinMenuContent
{
	FText Title;

	/** Small line under the title, such as the category of a card. May be empty. */
	FText Note;

	/** Text above the buttons. May be empty. */
	FText Body;
	TArray<FAshinMenuItem> Items;

	/** Escape, B or Menu on the gamepad. Empty when there is nowhere to go back to. */
	TFunction<void()> Back;

	/** Keys that leave all pages at once, and what they do. */
	TArray<FKey> CloseKeys;
	TFunction<void()> Close;
};

/** A button that knows its place in the menu. */
UCLASS()
class ASHIN_API UAshinMenuButton : public UButton
{
	GENERATED_BODY()

public:
	/** Reports clicks with the given number. */
	void Setup(int32 InIndex);

	DECLARE_DELEGATE_OneParam(FOnChosen, int32);
	FOnChosen OnChosen;

private:
	UFUNCTION()
	void HandleClicked();

	int32 Index = 0;
};

/** A title, an optional text and a column of buttons: menus, slots, questions and the book of routes. */
UCLASS()
class ASHIN_API UAshinMenuPage : public UAshinPage
{
	GENERATED_BODY()

public:
	/** Fills the page. Call once, before opening it. */
	void Setup(FAshinMenuContent InContent, int32 FocusedItem);

protected:
	virtual UWidget* GetFocusTarget() const override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	void Choose(int32 Index);
	void ShowFocus(int32 Index);
	void PlayMenuSound(const TCHAR* Event) const;

	UPROPERTY()
	TArray<TObjectPtr<UAshinMenuButton>> Buttons;

	UPROPERTY()
	TObjectPtr<UAshinSoundBank> Sounds;

	FAshinMenuContent Content;
	int32 Focused = 0;
};
