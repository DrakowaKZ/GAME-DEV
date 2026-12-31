#include "UI/AshinMenuPage.h"

#include "Audio/AshinSoundBank.h"
#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateColorBrush.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Components/Border.h"
#include "Components/ButtonSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "InputCoreTypes.h"
#include "UI/AshinUiStyle.h"

namespace AshinMenuLayout
{
	constexpr float PanelWidth = 960.0f;
}

void UAshinMenuButton::Setup(int32 InIndex)
{
	Index = InIndex;
	OnClicked.AddDynamic(this, &UAshinMenuButton::HandleClicked);
}

void UAshinMenuButton::HandleClicked()
{
	OnChosen.ExecuteIfBound(Index);
}

void UAshinMenuPage::Setup(FAshinMenuContent InContent, int32 FocusedItem)
{
	Content = MoveTemp(InContent);
	Sounds = UAshinSoundBank::LoadAct1();

	UBorder* Shade = WidgetTree->ConstructWidget<UBorder>();
	Shade->SetBrush(FSlateColorBrush(AshinUiStyle::Plate()));
	Shade->SetHorizontalAlignment(HAlign_Center);
	Shade->SetVerticalAlignment(VAlign_Center);
	WidgetTree->RootWidget = Shade;

	USizeBox* Width = WidgetTree->ConstructWidget<USizeBox>();
	Width->SetWidthOverride(AshinMenuLayout::PanelWidth);
	Shade->SetContent(Width);

	UBorder* Panel = WidgetTree->ConstructWidget<UBorder>();
	Panel->SetBrush(FSlateRoundedBoxBrush(AshinUiStyle::Paper(), 16.0f));
	Panel->SetPadding(FMargin(56.0f, 40.0f));
	Width->AddChild(Panel);

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
	Panel->SetContent(Column);

	UTextBlock* Title = WidgetTree->ConstructWidget<UTextBlock>();
	Title->SetText(Content.Title);
	Title->SetFont(AshinUiStyle::Font(34.0f, /*bBold=*/true));
	Title->SetColorAndOpacity(FSlateColor(AshinUiStyle::Ink()));
	Title->SetAutoWrapText(true);
	Column->AddChildToVerticalBox(Title)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 20.0f));

	for (int32 Index = 0; Index < Content.Items.Num(); ++Index)
	{
		UAshinMenuButton* Button = WidgetTree->ConstructWidget<UAshinMenuButton>();
		Button->Setup(Index);
		Button->OnChosen.BindUObject(this, &UAshinMenuPage::Choose);
		Button->SetStyle(AshinUiStyle::ButtonStyle(/*bFocused=*/false));

		UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>();
		Label->SetText(Content.Items[Index].Label);
		Label->SetFont(AshinUiStyle::Font(26.0f));
		Label->SetColorAndOpacity(FSlateColor(FLinearColor::White));
		Label->SetAutoWrapText(true);
		Label->SetJustification(ETextJustify::Center);
		// Fill: with centred content a wrapped label measures itself too narrow and breaks early.
		CastChecked<UButtonSlot>(Button->AddChild(Label))->SetHorizontalAlignment(HAlign_Fill);

		Column->AddChildToVerticalBox(Button)->SetPadding(FMargin(0.0f, 8.0f));
		Buttons.Add(Button);
	}
	ShowFocus(FMath::Clamp(FocusedItem, 0, FMath::Max(Buttons.Num() - 1, 0)));
}

UWidget* UAshinMenuPage::GetFocusTarget() const
{
	return Buttons.IsValidIndex(Focused) ? Buttons[Focused] : nullptr;
}

FReply UAshinMenuPage::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();
	const bool bBackKey = Key == EKeys::Escape || Key == EKeys::Gamepad_FaceButton_Right || Key == EKeys::Gamepad_Special_Right;
	if (bBackKey && Content.Back && !InKeyEvent.IsRepeat())
	{
		// Copied: the action may replace this page.
		const TFunction<void()> Back = Content.Back;
		PlayMenuSound(TEXT("audio.ui.click"));
		Back();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UAshinMenuPage::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	for (int32 Index = 0; Index < Buttons.Num(); ++Index)
	{
		if (Index != Focused && Buttons[Index]->HasKeyboardFocus())
		{
			ShowFocus(Index);
			PlayMenuSound(TEXT("audio.ui.hover"));
			break;
		}
	}
}

void UAshinMenuPage::Choose(int32 Index)
{
	const TFunction<void()> Action = Content.Items[Index].Action;
	PlayMenuSound(TEXT("audio.ui.click"));
	Action();
}

void UAshinMenuPage::PlayMenuSound(const TCHAR* Event) const
{
	if (Sounds)
	{
		Sounds->PlayInterface(this, FGameplayTag::RequestGameplayTag(Event));
	}
}

void UAshinMenuPage::ShowFocus(int32 Index)
{
	if (Buttons.IsValidIndex(Focused))
	{
		Buttons[Focused]->SetStyle(AshinUiStyle::ButtonStyle(/*bFocused=*/false));
	}
	Focused = Index;
	if (Buttons.IsValidIndex(Focused))
	{
		Buttons[Focused]->SetStyle(AshinUiStyle::ButtonStyle(/*bFocused=*/true));
	}
}
