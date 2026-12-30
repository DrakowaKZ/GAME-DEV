#include "UI/AshinUiStyle.h"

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
}
