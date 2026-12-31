#include "UI/AshinPage.h"

#include "Components/Widget.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "Widgets/SViewport.h"

void UAshinPage::TakeInput()
{
	if (APlayerController* Player = GetOwningPlayer())
	{
		Player->SetInputMode(FInputModeUIOnly());
		Player->SetShowMouseCursor(true);
	}
	if (UWidget* Target = GetFocusTarget())
	{
		Target->SetKeyboardFocus();
	}
}

void UAshinPage::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	const ULocalPlayer* Player = GetOwningLocalPlayer();
	const TSharedPtr<SViewport> Viewport = Player && Player->ViewportClient ? Player->ViewportClient->GetGameViewportWidget() : nullptr;
	// Only from the viewport: focus in another window, such as the editor, is left alone.
	if (Viewport && Viewport->HasAnyUserFocus().IsSet())
	{
		TakeInput();
	}
}

FReply UAshinPage::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	UWidget* Target = GetFocusTarget();
	return Target ? FReply::Handled().SetUserFocus(Target->TakeWidget(), EFocusCause::Mouse) : FReply::Handled();
}
