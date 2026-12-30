#include "UI/AshinActMapScreen.h"

#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateColorBrush.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/ScaleBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Texture2D.h"
#include "InputCoreTypes.h"
#include "Misc/PackageName.h"
#include "Styling/SlateTypes.h"
#include "UI/AshinUiStyle.h"
#include "UI/AshinUiText.h"

namespace AshinActMapLayout
{
	/** Size of the map pictures; the pointer is placed in these units. */
	const FVector2D MapSize(1720.0, 820.0);

	UTextBlock* MakeText(UWidgetTree& Tree, const FString& Key, float Size, bool bBold)
	{
		UTextBlock* Text = Tree.ConstructWidget<UTextBlock>();
		Text->SetText(AshinUiText::Get(Key));
		Text->SetFont(AshinUiStyle::Font(Size, bBold));
		Text->SetColorAndOpacity(FSlateColor(AshinUiStyle::Ink()));
		Text->SetAutoWrapText(true);
		return Text;
	}

	FButtonStyle MakeButtonStyle()
	{
		const FLinearColor Fill = AshinUiStyle::Ink();
		// The outline is always there: with one button the focus must be visible from the start.
		FButtonStyle Style;
		Style.SetNormal(FSlateRoundedBoxBrush(Fill, 10.0f, AshinUiStyle::Accent(), 4.0f));
		Style.SetHovered(FSlateRoundedBoxBrush(Fill * 1.6f, 10.0f, AshinUiStyle::Accent(), 4.0f));
		Style.SetPressed(FSlateRoundedBoxBrush(Fill * 0.6f, 10.0f, AshinUiStyle::Accent(), 4.0f));
		Style.SetNormalPadding(FMargin(36.0f, 14.0f));
		Style.SetPressedPadding(FMargin(36.0f, 14.0f));
		return Style;
	}
}

void UAshinActMapScreen::Setup(const FString& Act, bool bBeforeAct)
{
	bGoesBack = !bBeforeAct;

	UBorder* Page = WidgetTree->ConstructWidget<UBorder>();
	Page->SetBrush(FSlateColorBrush(AshinUiStyle::Paper()));
	Page->SetPadding(FMargin(96.0f, 40.0f));
	WidgetTree->RootWidget = Page;

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
	Page->SetContent(Column);

	Column->AddChildToVerticalBox(AshinActMapLayout::MakeText(*WidgetTree, Act + TEXT(".map.title"), 40.0f, true));

	// The map takes what the texts leave, so larger text never pushes the button off the screen.
	UVerticalBoxSlot* MapSlot = Column->AddChildToVerticalBox(BuildMap(Act));
	MapSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	MapSlot->SetPadding(FMargin(0.0f, 20.0f));

	Column->AddChildToVerticalBox(AshinActMapLayout::MakeText(*WidgetTree, Act + TEXT(".map.place"), 24.0f, true));
	Column->AddChildToVerticalBox(AshinActMapLayout::MakeText(*WidgetTree, Act + TEXT(".map.time"), 24.0f, false));

	Button = WidgetTree->ConstructWidget<UButton>();
	Button->SetStyle(AshinActMapLayout::MakeButtonStyle());
	Button->OnClicked.AddDynamic(this, &UAshinActMapScreen::HandleClicked);
	UTextBlock* Label = AshinActMapLayout::MakeText(*WidgetTree, bBeforeAct ? TEXT("common.start_act") : TEXT("common.back"), 26.0f, true);
	Label->SetColorAndOpacity(FSlateColor(FLinearColor::White));
	Label->SetAutoWrapText(false);
	Button->AddChild(Label);
	UVerticalBoxSlot* ButtonSlot = Column->AddChildToVerticalBox(Button);
	ButtonSlot->SetHorizontalAlignment(HAlign_Right);
	ButtonSlot->SetPadding(FMargin(0.0f, 16.0f, 0.0f, 0.0f));
}

UWidget* UAshinActMapScreen::BuildMap(const FString& Act)
{
	UScaleBox* Scale = WidgetTree->ConstructWidget<UScaleBox>();
	Scale->SetStretch(EStretch::ScaleToFit);

	USizeBox* Frame = WidgetTree->ConstructWidget<USizeBox>();
	Frame->SetWidthOverride(static_cast<float>(AshinActMapLayout::MapSize.X));
	Frame->SetHeightOverride(static_cast<float>(AshinActMapLayout::MapSize.Y));
	Scale->AddChild(Frame);

	UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>();
	Frame->AddChild(Canvas);

	UImage* Picture = WidgetTree->ConstructWidget<UImage>();
	const FString Package = TEXT("/Game/Ashin/UI/Maps/T_Map_") + Act;
	UTexture2D* Texture = FPackageName::DoesPackageExist(Package) ? LoadObject<UTexture2D>(nullptr, *Package) : nullptr;
	if (Texture)
	{
		Picture->SetBrushFromTexture(Texture);
	}
	else
	{
		// The pictures are not in the open repository; without them the screen still works.
		Picture->SetBrush(FSlateRoundedBoxBrush(FLinearColor(FColor(0xE2, 0xE7, 0xDC)), 8.0f, AshinUiStyle::Ink(), 2.0f));
	}
	UCanvasPanelSlot* PictureSlot = Canvas->AddChildToCanvas(Picture);
	PictureSlot->SetPosition(FVector2D::ZeroVector);
	PictureSlot->SetSize(AshinActMapLayout::MapSize);

	// An outline and a name, not colour alone, show the place.
	UImage* Region = WidgetTree->ConstructWidget<UImage>();
	Region->SetBrush(FSlateRoundedBoxBrush(FLinearColor::Transparent, 110.0f, AshinUiStyle::Accent(), 6.0f));
	UCanvasPanelSlot* RegionSlot = Canvas->AddChildToCanvas(Region);
	RegionSlot->SetPosition(FVector2D(660.0, 247.0));
	RegionSlot->SetSize(FVector2D(390.0, 220.0));

	UBorder* Marker = WidgetTree->ConstructWidget<UBorder>();
	Marker->SetBrush(FSlateRoundedBoxBrush(FLinearColor::White, 8.0f, AshinUiStyle::Accent(), 2.0f));
	Marker->SetPadding(FMargin(20.0f, 8.0f));
	UTextBlock* MarkerText = AshinActMapLayout::MakeText(*WidgetTree, Act + TEXT(".map.marker"), 36.0f, true);
	MarkerText->SetAutoWrapText(false);
	Marker->SetContent(MarkerText);
	UCanvasPanelSlot* MarkerSlot = Canvas->AddChildToCanvas(Marker);
	MarkerSlot->SetAutoSize(true);
	MarkerSlot->SetPosition(FVector2D(1080.0, 200.0));
	return Scale;
}

void UAshinActMapScreen::FocusButton()
{
	Button->SetKeyboardFocus();
}

FReply UAshinActMapScreen::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();
	if (bGoesBack && (Key == EKeys::Escape || Key == EKeys::Gamepad_FaceButton_Right))
	{
		HandleClicked();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UAshinActMapScreen::HandleClicked()
{
	OnClosed.Broadcast();
}
