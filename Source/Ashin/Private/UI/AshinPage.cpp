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

void UAshinPage::SetCloseKeys(TArray<FKey> Keys, TFunction<void()> Close)
{
	CloseKeys = MoveTemp(Keys);
	CloseAction = MoveTemp(Close);
}

TFunction<void()> UAshinPage::FindKeyAction(const FKey& Key)
{
	return CloseKeys.Contains(Key) ? CloseAction : TFunction<void()>();
}

FReply UAshinPage::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (!FindKeyAction(InKeyEvent.GetKey()))
	{
		return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
	}
	// A repeat may come from the press that opened the page.
	if (!InKeyEvent.IsRepeat())
	{
		PressedKey = InKeyEvent.GetKey();
	}
	return FReply::Handled();
}

FReply UAshinPage::NativeOnKeyUp(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (!PressedKey.IsValid() || InKeyEvent.GetKey() != PressedKey)
	{
		return Super::NativeOnKeyUp(InGeometry, InKeyEvent);
	}
	PressedKey = FKey();
	// Held here: the action may replace this page.
	if (const TFunction<void()> Action = FindKeyAction(InKeyEvent.GetKey()))
	{
		Action();
	}
	return FReply::Handled();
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
