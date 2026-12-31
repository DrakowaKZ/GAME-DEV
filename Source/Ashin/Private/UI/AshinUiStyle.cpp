#include "UI/AshinUiStyle.h"

#include "Brushes/SlateRoundedBoxBrush.h"
#include "Styling/CoreStyle.h"
#include "UI/AshinUiSettings.h"

namespace AshinUiStyle
{
	FLinearColor Ink()
	{
		return FLinearColor(FColor(0x17, 0x33, 0x3D));
	}

	FLinearColor Paper()
	{
		return FLinearColor(FColor(0xF5, 0xF2, 0xE9));
	}

	FLinearColor Accent()
	{
		return FLinearColor(FColor(0xB0, 0x4F, 0x3A));
	}

	FLinearColor Plate()
	{
		return FLinearColor(0.01f, 0.01f, 0.01f, 0.75f);
	}

	FSlateFontInfo Font(float Size, bool bBold)
	{
		return FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", Size * UAshinUiSettings::Get().GetTextScale());
	}

	FButtonStyle ButtonStyle(bool bFocused)
	{
		const FLinearColor Fill = Ink();
		// The outline keeps its width without the focus, so the button does not jump.
		const FLinearColor Outline = bFocused ? Accent() : Paper();
		FButtonStyle Style;
		Style.SetNormal(FSlateRoundedBoxBrush(Fill, 10.0f, Outline, 4.0f));
		Style.SetHovered(FSlateRoundedBoxBrush(Fill * 1.6f, 10.0f, Outline, 4.0f));
		Style.SetPressed(FSlateRoundedBoxBrush(Fill * 0.6f, 10.0f, Outline, 4.0f));
		Style.SetNormalPadding(FMargin(36.0f, 14.0f));
		Style.SetPressedPadding(FMargin(36.0f, 14.0f));
		return Style;
	}
}
