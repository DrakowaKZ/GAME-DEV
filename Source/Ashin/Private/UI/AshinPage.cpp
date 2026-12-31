#include "UI/AshinPage.h"

#include "Components/Widget.h"

void UAshinPage::TakeFocus()
{
	if (UWidget* Target = GetFocusTarget())
	{
		Target->SetKeyboardFocus();
	}
}

FReply UAshinPage::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	UWidget* Target = GetFocusTarget();
	return Target ? FReply::Handled().SetUserFocus(Target->TakeWidget(), EFocusCause::Mouse) : FReply::Handled();
}
