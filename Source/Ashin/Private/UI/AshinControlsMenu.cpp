#include "UI/AshinControlsMenu.h"

#include "Engine/LocalPlayer.h"
#include "Player/AshinInputSubsystem.h"
#include "UI/AshinInputPrompt.h"
#include "UI/AshinMenuPage.h"
#include "UI/AshinUiText.h"

namespace AshinControls
{
	FText ActionName(FName Id)
	{
		return AshinUiText::Get(TEXT("action.") + Id.ToString());
	}

	const FAshinKeyBindings& Bindings(const ULocalPlayer& Player)
	{
		return Player.GetSubsystem<UAshinInputSubsystem>()->GetBindings();
	}
}

void UAshinControlsMenu::ShowKeys(bool bGamepad, TFunction<void()> Return, int32 FocusedItem)
{
	bGamepadList = bGamepad;
	ReturnTo = MoveTemp(Return);

	FAshinMenuContent Menu;
	Menu.Title = AshinUiText::Get(bGamepad ? TEXT("controls.gamepad") : TEXT("controls.keyboard"));
	Menu.Body = AshinUiText::Get(bGamepad ? TEXT("controls.gamepad.fixed") : TEXT("controls.keyboard.fixed"));
	for (const FAshinKeyBinding& Binding : AshinControls::Bindings(*GetLocalPlayer()).GetAll())
	{
		if (const FKey& Key = Binding.Get(bGamepad); Key.IsValid())
		{
			Menu.Items.Add({
				FText::Format(AshinUiText::Get(TEXT("controls.line")), AshinControls::ActionName(Binding.Id), AshinInputPrompt::KeyLabel(Key)),
				[this, Id = Binding.Id] { AskKey(Id); } });
		}
	}
	Menu.Items.Add({ AshinUiText::Get(TEXT("controls.reset")), [this]
	{
		GetLocalPlayer()->GetSubsystem<UAshinInputSubsystem>()->ResetKeys(bGamepadList);
		ShowList(NAME_None);
	} });
	Menu.Items.Add({ AshinUiText::Get(TEXT("common.back")), ReturnTo });
	Menu.Back = ReturnTo;
	UAshinMenuPage::Show(*GetLocalPlayer(), MoveTemp(Menu), FocusedItem);
}

void UAshinControlsMenu::ShowList(FName Id)
{
	int32 Item = 0;
	int32 FocusedItem = 0;
	for (const FAshinKeyBinding& Binding : AshinControls::Bindings(*GetLocalPlayer()).GetAll())
	{
		if (Binding.Id == Id)
		{
			FocusedItem = Item;
		}
		Item += Binding.Get(bGamepadList).IsValid() ? 1 : 0;
	}
	// Copied: ShowKeys replaces it.
	const TFunction<void()> Return = ReturnTo;
	ShowKeys(bGamepadList, Return, FocusedItem);
}

void UAshinControlsMenu::AskKey(FName Id)
{
	const FKey Current = AshinControls::Bindings(*GetLocalPlayer()).Find(Id, bGamepadList);
	FAshinMenuContent Page;
	Page.Title = AshinControls::ActionName(Id);
	Page.Body = FText::Format(AshinUiText::Get(bGamepadList ? TEXT("controls.press_gamepad") : TEXT("controls.press_keyboard")),
		AshinInputPrompt::KeyLabel(Current));
	Page.CanCapture = [bGamepad = bGamepadList](const FKey& Key)
	{
		return Key == EKeys::Escape || FAshinKeyBindings::CanAssign(Key, bGamepad);
	};
	Page.Capture = [this, Id](const FKey& Key) { HandleKey(Id, Key); };
	UAshinMenuPage::Show(*GetLocalPlayer(), MoveTemp(Page), 0);
}

void UAshinControlsMenu::HandleKey(FName Id, const FKey& Key)
{
	// Esc cancels, except where it is the usual choice: for the pause on the keyboard.
	if (Key == EKeys::Escape && (bGamepadList || Id != FName(TEXT("Pause"))))
	{
		ShowList(Id);
		return;
	}
	const FName Owner = AshinControls::Bindings(*GetLocalPlayer()).FindOwner(Key);
	if (!Owner.IsNone() && Owner != Id)
	{
		ShowConflict(Id, Key);
		return;
	}
	GetLocalPlayer()->GetSubsystem<UAshinInputSubsystem>()->SetKey(Id, Key);
	ShowList(Id);
}

void UAshinControlsMenu::ShowConflict(FName Id, const FKey& Key)
{
	const FAshinKeyBindings& Bindings = AshinControls::Bindings(*GetLocalPlayer());
	const FText Owner = AshinControls::ActionName(Bindings.FindOwner(Key));
	FAshinMenuContent Page;
	Page.Title = FText::Format(AshinUiText::Get(TEXT("controls.taken")), AshinInputPrompt::KeyLabel(Key), Owner);
	Page.Body = FText::Format(AshinUiText::Get(TEXT("controls.after_swap")),
		AshinControls::ActionName(Id), AshinInputPrompt::KeyLabel(Key),
		Owner, AshinInputPrompt::KeyLabel(Bindings.Find(Id, Key.IsGamepadKey())));
	Page.Items.Add({ AshinUiText::Get(TEXT("controls.swap")), [this, Id, Key]
	{
		GetLocalPlayer()->GetSubsystem<UAshinInputSubsystem>()->SetKey(Id, Key);
		ShowList(Id);
	} });
	Page.Items.Add({ AshinUiText::Get(TEXT("controls.other")), [this, Id] { AskKey(Id); } });
	Page.Back = [this, Id] { ShowList(Id); };
	Page.Items.Add({ AshinUiText::Get(TEXT("common.back")), Page.Back });
	UAshinMenuPage::Show(*GetLocalPlayer(), MoveTemp(Page), 0);
}
