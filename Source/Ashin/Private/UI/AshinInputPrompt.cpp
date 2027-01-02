#include "UI/AshinInputPrompt.h"

#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "CommonInputSubsystem.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "UI/AshinUiStyle.h"
#include "UI/AshinUiText.h"

FKey AshinInputPrompt::ChooseKey(const TArray<FKey>& Keys, bool bGamepad)
{
	const FKey* Found = Keys.FindByPredicate([bGamepad](const FKey& Key)
	{
		return Key.IsValid() && Key.IsGamepadKey() == bGamepad;
	});
	return Found ? *Found : EKeys::Invalid;
}

FText AshinInputPrompt::KeyLabel(const FKey& Key)
{
	const FString TextKey = TEXT("key.") + Key.ToString();
	return AshinUiText::Has(TextKey) ? AshinUiText::Get(TextKey) : Key.GetDisplayName(/*bLongDisplayName=*/false);
}

void UAshinInputPrompt::SetAction(const UInputAction* InAction, const FText& InDescription)
{
	Action = InAction;
	DescriptionText->SetText(InDescription);
	Refresh();
}

void UAshinInputPrompt::Refresh()
{
	const ULocalPlayer* Player = GetOwningLocalPlayer();
	const UCommonInputSubsystem* Device = UCommonInputSubsystem::Get(Player);
	const UEnhancedInputLocalPlayerSubsystem* Input = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(Player);
	FKey Key = EKeys::Invalid;
	if (Action && Device && Input)
	{
		const bool bGamepad = Device->GetCurrentInputType() == ECommonInputType::Gamepad;
		Key = AshinInputPrompt::ChooseKey(Input->QueryKeysMappedToAction(Action), bGamepad);
	}
	if (Key.IsValid())
	{
		KeyText->SetText(AshinInputPrompt::KeyLabel(Key));
	}
	// Nothing to press on this device: a prompt without a key would only confuse.
	SetVisibility(Key.IsValid() ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
}

void UAshinInputPrompt::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	UBorder* Plate = WidgetTree->ConstructWidget<UBorder>();
	Plate->SetBrush(FSlateRoundedBoxBrush(AshinUiStyle::Plate(), 12.0f));
	Plate->SetPadding(FMargin(16.0f, 10.0f));
	WidgetTree->RootWidget = Plate;

	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
	Plate->SetContent(Row);

	UBorder* KeyFrame = WidgetTree->ConstructWidget<UBorder>();
	KeyFrame->SetBrush(FSlateRoundedBoxBrush(FLinearColor::Transparent, 6.0f, FLinearColor::White, 2.0f));
	KeyFrame->SetPadding(FMargin(10.0f, 2.0f));
	Row->AddChildToHorizontalBox(KeyFrame)->SetVerticalAlignment(VAlign_Center);

	KeyText = WidgetTree->ConstructWidget<UTextBlock>();
	KeyText->SetFont(AshinUiStyle::Font(20.0f, /*bBold=*/true));
	KeyFrame->SetContent(KeyText);

	DescriptionText = WidgetTree->ConstructWidget<UTextBlock>();
	DescriptionText->SetFont(AshinUiStyle::Font(20.0f));
	UHorizontalBoxSlot* DescriptionSlot = Row->AddChildToHorizontalBox(DescriptionText);
	DescriptionSlot->SetPadding(FMargin(14.0f, 0.0f, 0.0f, 0.0f));
	DescriptionSlot->SetVerticalAlignment(VAlign_Center);
}

void UAshinInputPrompt::NativeConstruct()
{
	Super::NativeConstruct();
	if (UCommonInputSubsystem* Device = UCommonInputSubsystem::Get(GetOwningLocalPlayer()))
	{
		InputMethodHandle = Device->OnInputMethodChangedNative.AddUObject(this, &UAshinInputPrompt::HandleInputMethodChanged);
	}
	if (UEnhancedInputLocalPlayerSubsystem* Input = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetOwningLocalPlayer()))
	{
		Input->ControlMappingsRebuiltDelegate.AddUniqueDynamic(this, &UAshinInputPrompt::Refresh);
	}
	Refresh();
}

void UAshinInputPrompt::NativeDestruct()
{
	if (UCommonInputSubsystem* Device = UCommonInputSubsystem::Get(GetOwningLocalPlayer()))
	{
		Device->OnInputMethodChangedNative.Remove(InputMethodHandle);
	}
	if (UEnhancedInputLocalPlayerSubsystem* Input = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetOwningLocalPlayer()))
	{
		Input->ControlMappingsRebuiltDelegate.RemoveDynamic(this, &UAshinInputPrompt::Refresh);
	}
	Super::NativeDestruct();
}

void UAshinInputPrompt::HandleInputMethodChanged(ECommonInputType NewType)
{
	Refresh();
}
