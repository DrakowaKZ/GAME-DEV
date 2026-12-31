#include "UI/AshinMenuPage.h"

#include "AshinLog.h"
#include "Audio/AshinSoundBank.h"
#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateColorBrush.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Components/Border.h"
#include "Components/ButtonSlot.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "UI/AshinUiStyle.h"
#include "UI/AshinUiSubsystem.h"

namespace AshinMenuLayout
{
	constexpr float PanelWidth = 960.0f;

	/** Longer pages scroll to the focused button. The screen is 1080 units high, the panel adds its padding. */
	constexpr float MaxContentHeight = 940.0f;

	UTextBlock* MakeText(UWidgetTree& Tree, const FText& Text, float Size, bool bBold, const FLinearColor& Color)
	{
		UTextBlock* Block = Tree.ConstructWidget<UTextBlock>();
		Block->SetText(Text);
		Block->SetFont(AshinUiStyle::Font(Size, bBold));
		Block->SetColorAndOpacity(FSlateColor(Color));
		Block->SetAutoWrapText(true);
		return Block;
	}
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
	// A page that waits for a key takes the focus itself: no button may answer the key.
	SetIsFocusable(static_cast<bool>(Content.Capture));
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
	USizeBox* Height = WidgetTree->ConstructWidget<USizeBox>();
	Height->SetMaxDesiredHeight(AshinMenuLayout::MaxContentHeight);
	Panel->SetContent(Height);
	UScrollBox* Scroll = WidgetTree->ConstructWidget<UScrollBox>();
	Scroll->SetScrollWhenFocusChanges(EScrollWhenFocusChanges::InstantScroll);
	Height->AddChild(Scroll);
	Scroll->AddChild(Column);

	UTextBlock* Title = AshinMenuLayout::MakeText(*WidgetTree, Content.Title, 34.0f, /*bBold=*/true, AshinUiStyle::Ink());
	Column->AddChildToVerticalBox(Title)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 20.0f));
	if (!Content.Note.IsEmpty())
	{
		Column->AddChildToVerticalBox(AshinMenuLayout::MakeText(*WidgetTree, Content.Note, 20.0f, /*bBold=*/true, AshinUiStyle::Accent()));
	}
	if (!Content.Body.IsEmpty())
	{
		UTextBlock* Body = AshinMenuLayout::MakeText(*WidgetTree, Content.Body, 24.0f, /*bBold=*/false, AshinUiStyle::Ink());
		Column->AddChildToVerticalBox(Body)->SetPadding(FMargin(0.0f, 8.0f, 0.0f, 20.0f));
	}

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

UAshinMenuPage* UAshinMenuPage::Show(ULocalPlayer& Player, FAshinMenuContent Content, int32 FocusedItem)
{
	APlayerController* Controller = Player.GetPlayerController(nullptr);
	if (!Controller)
	{
		UE_LOG(LogAshin, Error, TEXT("A menu needs a player controller."));
		return nullptr;
	}
	UAshinMenuPage* Page = CreateWidget<UAshinMenuPage>(Controller, UAshinMenuPage::StaticClass());
	Page->Setup(MoveTemp(Content), FocusedItem);
	Player.GetSubsystem<UAshinUiSubsystem>()->OpenPage(Page);
	return Page;
}

UWidget* UAshinMenuPage::GetFocusTarget() const
{
	if (Content.Capture)
	{
		return const_cast<UAshinMenuPage*>(this);
	}
	return Buttons.IsValidIndex(Focused) ? Buttons[Focused] : nullptr;
}

TFunction<void()> UAshinMenuPage::FindKeyAction(const FKey& Key)
{
	if (Content.Capture && Content.CanCapture(Key))
	{
		return [Capture = Content.Capture, Key] { Capture(Key); };
	}
	const bool bBackKey = Key == EKeys::Escape || Key == EKeys::Gamepad_FaceButton_Right || Key == EKeys::Gamepad_Special_Right;
	if (bBackKey && Content.Back)
	{
		return [this, Back = Content.Back]
		{
			PlayMenuSound(TEXT("audio.ui.click"));
			Back();
		};
	}
	return Super::FindKeyAction(Key);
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
