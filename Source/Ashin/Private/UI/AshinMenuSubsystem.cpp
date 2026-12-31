#include "UI/AshinMenuSubsystem.h"

#include "AshinLog.h"
#include "Core/Progress/AshinProgressSubsystem.h"
#include "Core/Save/AshinSaveSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/PackageName.h"
#include "UI/AshinJournalSubsystem.h"
#include "UI/AshinUiSettings.h"
#include "UI/AshinUiSubsystem.h"
#include "UI/AshinUiText.h"

namespace AshinMenus
{
	const TCHAR* const FirstScene = TEXT("act1.scene01");
	const TCHAR* const StartLevel = TEXT("/Engine/Maps/Entry");
	const TCHAR* const StartOptions = TEXT("game=/Script/Ashin.AshinMenuGameMode");

	/** Places of the lines that return to the pause, to keep the focus on them. */
	constexpr int32 PauseJournalItem = 1;
	constexpr int32 PauseTextSizeItem = 2;

	UAshinSaveSubsystem* Saves(const ULocalPlayer* Player)
	{
		return UGameInstance::GetSubsystem<UAshinSaveSubsystem>(Player->GetGameInstance());
	}
}

FString UAshinMenuSubsystem::LevelForScene(const FString& Scene)
{
	FString Act;
	FString Number;
	const FString& Known = Scene.IsEmpty() ? FString(AshinMenus::FirstScene) : Scene;
	if (!Known.Split(TEXT(".scene"), &Act, &Number) || !Act.RemoveFromStart(TEXT("act")) || !Act.IsNumeric() || !Number.IsNumeric())
	{
		return FString();
	}
	return FString::Printf(TEXT("/Game/Ashin/Maps/Act%s/L_Act%s_%s"), *Act, *Act, *Number);
}

FText UAshinMenuSubsystem::SlotLabel(int32 Slot, const FAshinSlotInfo& Info)
{
	const FText Number = FText::AsNumber(Slot);
	const auto Dated = [&Info, &Number](const TCHAR* Key)
	{
		// Whole minutes: the two clock readings differ by a moment.
		const FTimespan ToLocal = FTimespan::FromMinutes(FMath::RoundToDouble((FDateTime::Now() - FDateTime::UtcNow()).GetTotalMinutes()));
		const FString Date = (Info.SavedAt + ToLocal).ToString(*AshinUiText::Get(TEXT("slot.date_format")).ToString());
		return FText::Format(AshinUiText::Get(Key), Number, FText::FromString(Date));
	};
	switch (Info.State)
	{
	case EAshinSlotState::Ready:
		return Dated(TEXT("slot.ready"));
	case EAshinSlotState::Recovered:
		return Dated(TEXT("slot.recovered"));
	case EAshinSlotState::Unreadable:
		return FText::Format(AshinUiText::Get(TEXT("slot.unreadable")), Number);
	case EAshinSlotState::NewerFormat:
		return FText::Format(AshinUiText::Get(TEXT("slot.newer")), Number);
	default:
		return FText::Format(AshinUiText::Get(TEXT("slot.empty")), Number);
	}
}

void UAshinMenuSubsystem::ShowStartMenu()
{
	ShowStart(0);
}

void UAshinMenuSubsystem::ShowStart(int32 FocusedItem)
{
	FAshinMenuContent Menu;
	Menu.Title = AshinUiText::Get(TEXT("menu.start.title"));
	// Without a readable slot there is nothing to continue, so the line is not shown.
	if (const int32 Latest = AshinMenus::Saves(GetLocalPlayer())->GetLatestSlot())
	{
		Menu.Items.Add({ AshinUiText::Get(TEXT("menu.continue")), [this, Latest] { Continue(Latest); } });
	}
	Menu.Items.Add({ AshinUiText::Get(TEXT("menu.new_game")), [this] { ShowNewGame(); } });
	const int32 TextSizeIndex = Menu.Items.Num();
	Menu.Items.Add(TextSizeItem([this, TextSizeIndex] { ShowStart(TextSizeIndex); }));
	Menu.Items.Add({ AshinUiText::Get(TEXT("menu.quit")), [this] { Quit(); } });
	Open(MoveTemp(Menu), FocusedItem);
}

void UAshinMenuSubsystem::TogglePause()
{
	const UAshinPage* Page = GetLocalPlayer()->GetSubsystem<UAshinUiSubsystem>()->GetPage();
	if (!Page)
	{
		ShowPause(0);
	}
	else if (Page == PausePage.Get())
	{
		CloseMenu();
	}
}

void UAshinMenuSubsystem::ShowPause(int32 FocusedItem)
{
	FAshinMenuContent Menu;
	Menu.Title = AshinUiText::Get(TEXT("menu.pause.title"));
	Menu.Items.Add({ AshinUiText::Get(TEXT("menu.continue")), [this] { CloseMenu(); } });
	Menu.Items.Add({ AshinUiText::Get(TEXT("menu.journal")), [this]
	{
		GetLocalPlayer()->GetSubsystem<UAshinJournalSubsystem>()->OpenFrom([this] { ShowPause(AshinMenus::PauseJournalItem); });
	} });
	Menu.Items.Add(TextSizeItem([this] { ShowPause(AshinMenus::PauseTextSizeItem); }));
	Menu.Items.Add({ AshinUiText::Get(TEXT("menu.to_start")), [this] { Leave([this] { OpenStartLevel(); }); } });
	Menu.Items.Add({ AshinUiText::Get(TEXT("menu.quit")), [this] { Leave([this] { Quit(); }); } });
	Menu.Back = [this] { CloseMenu(); };
	Open(MoveTemp(Menu), FocusedItem);
	PausePage = GetLocalPlayer()->GetSubsystem<UAshinUiSubsystem>()->GetPage();
}

void UAshinMenuSubsystem::ShowNewGame()
{
	const UAshinSaveSubsystem* Saves = AshinMenus::Saves(GetLocalPlayer());
	FAshinMenuContent Menu;
	Menu.Title = AshinUiText::Get(TEXT("menu.new_game.title"));
	int32 FirstEmpty = INDEX_NONE;
	for (int32 Slot = 1; Slot <= Saves->GetSlotCount(); ++Slot)
	{
		const FAshinSlotInfo Info = Saves->GetSlotInfo(Slot);
		const bool bEmpty = Info.State == EAshinSlotState::Empty;
		if (bEmpty && FirstEmpty == INDEX_NONE)
		{
			FirstEmpty = Menu.Items.Num();
		}
		Menu.Items.Add({ SlotLabel(Slot, Info), [this, Slot, bEmpty]
		{
			if (bEmpty)
			{
				Begin(Slot);
			}
			else
			{
				AskToReplace(Slot);
			}
		} });
	}
	Menu.Items.Add({ AshinUiText::Get(TEXT("common.back")), [this] { ShowStartMenu(); } });
	Menu.Back = [this] { ShowStartMenu(); };
	// With no empty slot the focus is on "Back", away from somebody's record.
	const int32 FocusedItem = FirstEmpty != INDEX_NONE ? FirstEmpty : Menu.Items.Num() - 1;
	Open(MoveTemp(Menu), FocusedItem);
}

void UAshinMenuSubsystem::AskToReplace(int32 Slot)
{
	FAshinMenuContent Menu;
	Menu.Title = AshinUiText::Get(TEXT("menu.replace.title"));
	Menu.Items.Add({ AshinUiText::Get(TEXT("common.back")), [this] { ShowNewGame(); } });
	Menu.Items.Add({ AshinUiText::Get(TEXT("menu.replace")), [this, Slot]
	{
		if (AshinMenus::Saves(GetLocalPlayer())->DeleteSlot(Slot))
		{
			Begin(Slot);
		}
		else
		{
			ShowNewGame();
		}
	} });
	Menu.Back = [this] { ShowNewGame(); };
	Open(MoveTemp(Menu));
}

void UAshinMenuSubsystem::Begin(int32 Slot)
{
	if (AshinMenus::Saves(GetLocalPlayer())->StartNewCampaign(Slot))
	{
		OpenCurrentLevel();
	}
	else
	{
		ShowNewGame();
	}
}

void UAshinMenuSubsystem::Continue(int32 Slot)
{
	if (AshinMenus::Saves(GetLocalPlayer())->ContinueCampaign(Slot))
	{
		OpenCurrentLevel();
	}
	else
	{
		ShowStartMenu();
	}
}

void UAshinMenuSubsystem::OpenCurrentLevel()
{
	const UAshinProgressSubsystem* Progress = UGameInstance::GetSubsystem<UAshinProgressSubsystem>(GetLocalPlayer()->GetGameInstance());
	const FGameplayTag Scene = Progress->GetSnapshot().Scene;
	const FString Level = LevelForScene(Scene.IsValid() ? Scene.ToString() : FString());
	if (Level.IsEmpty() || !FPackageName::DoesPackageExist(Level))
	{
		UE_LOG(LogAshin, Error, TEXT("No level for scene '%s' (%s)."), *Scene.ToString(), *Level);
		FAshinMenuContent Menu;
		Menu.Title = AshinUiText::Get(TEXT("menu.failed.title"));
		Menu.Items.Add({ AshinUiText::Get(TEXT("common.back")), [this] { ShowStartMenu(); } });
		Menu.Back = [this] { ShowStartMenu(); };
		Open(MoveTemp(Menu));
		return;
	}
	CloseMenu();
	UGameplayStatics::OpenLevel(GetLocalPlayer()->GetWorld(), FName(*Level));
}

void UAshinMenuSubsystem::Leave(TFunction<void()> Exit)
{
	if (AshinMenus::Saves(GetLocalPlayer())->SaveNow())
	{
		Exit();
		return;
	}
	FAshinMenuContent Menu;
	Menu.Title = AshinUiText::Get(TEXT("menu.save_failed.title"));
	Menu.Items.Add({ AshinUiText::Get(TEXT("common.back")), [this] { ShowPause(0); } });
	Menu.Items.Add({ AshinUiText::Get(TEXT("menu.leave_unsaved")), MoveTemp(Exit) });
	Menu.Back = [this] { ShowPause(0); };
	Open(MoveTemp(Menu));
}

void UAshinMenuSubsystem::OpenStartLevel()
{
	CloseMenu();
	UGameplayStatics::OpenLevel(GetLocalPlayer()->GetWorld(), FName(AshinMenus::StartLevel), /*bAbsolute=*/true, AshinMenus::StartOptions);
}

void UAshinMenuSubsystem::Quit()
{
	UKismetSystemLibrary::QuitGame(GetLocalPlayer()->GetWorld(), GetLocalPlayer()->GetPlayerController(nullptr), EQuitPreference::Quit, /*bIgnorePlatformRestrictions=*/false);
}

void UAshinMenuSubsystem::Open(FAshinMenuContent Content, int32 FocusedItem)
{
	APlayerController* Player = GetLocalPlayer()->GetPlayerController(nullptr);
	if (!Player)
	{
		UE_LOG(LogAshin, Error, TEXT("A menu needs a player controller."));
		return;
	}
	UAshinMenuPage* Page = CreateWidget<UAshinMenuPage>(Player, UAshinMenuPage::StaticClass());
	Page->Setup(MoveTemp(Content), FocusedItem);
	GetLocalPlayer()->GetSubsystem<UAshinUiSubsystem>()->OpenPage(Page);
}

void UAshinMenuSubsystem::CloseMenu()
{
	GetLocalPlayer()->GetSubsystem<UAshinUiSubsystem>()->ClosePage();
}

FAshinMenuItem UAshinMenuSubsystem::TextSizeItem(TFunction<void()> Reopen) const
{
	const int32 Percent = FMath::RoundToInt32(UAshinUiSettings::Get().GetTextScale() * 100.0f);
	return { FText::Format(AshinUiText::Get(TEXT("menu.text_size")), FText::AsNumber(Percent)), [Reopen = MoveTemp(Reopen)]
	{
		UAshinUiSettings& Settings = UAshinUiSettings::Get();
		Settings.StepTextScale();
		Settings.SaveConfig();
		Reopen();
	} };
}
