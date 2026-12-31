#include "UI/AshinSubtitle.h"

#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "UI/AshinUiStyle.h"
#include "UI/AshinUiText.h"

namespace AshinSubtitleLayout
{
	constexpr float Width = 1100.0f;

	/** Distance from the bottom, above the combat prompts at 150% text. */
	constexpr double Bottom = 160.0;
}

void UAshinSubtitle::Setup(const FText& Speaker, const FText& Text)
{
	SetVisibility(ESlateVisibility::HitTestInvisible);
	UCanvasPanel* Screen = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = Screen;

	USizeBox* Width = WidgetTree->ConstructWidget<USizeBox>();
	Width->SetWidthOverride(AshinSubtitleLayout::Width);
	UCanvasPanelSlot* WidthSlot = Screen->AddChildToCanvas(Width);
	WidthSlot->SetAutoSize(true);
	WidthSlot->SetAnchors(FAnchors(0.5f, 1.0f));
	WidthSlot->SetAlignment(FVector2D(0.5, 1.0));
	WidthSlot->SetPosition(FVector2D(0.0, -AshinSubtitleLayout::Bottom));

	UBorder* Plate = WidgetTree->ConstructWidget<UBorder>();
	Plate->SetBrush(FSlateRoundedBoxBrush(AshinUiStyle::Plate(), 12.0f));
	Plate->SetPadding(FMargin(24.0f, 14.0f));
	Width->AddChild(Plate);

	UTextBlock* Line = WidgetTree->ConstructWidget<UTextBlock>();
	Line->SetText(FText::Format(AshinUiText::Get(TEXT("subtitle.line")), Speaker, Text));
	Line->SetFont(AshinUiStyle::Font(24.0f));
	Line->SetColorAndOpacity(FSlateColor(FLinearColor::White));
	Line->SetAutoWrapText(true);
	Line->SetJustification(ETextJustify::Center);
	Plate->SetContent(Line);
}
