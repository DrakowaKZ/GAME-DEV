// Pictures of the interface for review, without playing up to each screen:
//   UnrealEditor-Cmd.exe Ashin.uproject /Engine/Maps/Entry -game -windowed -ResX=1280 -ResY=720 -ExecCmds="Ashin.UiShots"
// Files: Saved/Screenshots/AshinUI/<height>_<screen>_<text size>.png. The game quits at the end.

#include "AshinLog.h"
#include "Combat/AshinCombatComponent.h"
#include "CommonInputSubsystem.h"
#include "Containers/Ticker.h"
#include "Core/Progress/AshinProgressSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMisc.h"
#include "Misc/Paths.h"
#include "Player/AshinInputSubsystem.h"
#include "UI/AshinControlsMenu.h"
#include "UI/AshinInputPrompt.h"
#include "UI/AshinJournalSubsystem.h"
#include "UI/AshinMenuSubsystem.h"
#include "UI/AshinUiSettings.h"
#include "UI/AshinUiSubsystem.h"
#include "UI/AshinUiText.h"
#include "UnrealClient.h"

#if !UE_BUILD_SHIPPING

namespace AshinUiShots
{
	const TCHAR* const Act = TEXT("act1");

	struct FShot
	{
		const TCHAR* Name;
		float TextScale;
		void (*Open)(ULocalPlayer& Player);
	};

	UAshinUiSubsystem& Ui(ULocalPlayer& Player)
	{
		return *Player.GetSubsystem<UAshinUiSubsystem>();
	}

	UAshinMenuSubsystem& Menus(ULocalPlayer& Player)
	{
		return *Player.GetSubsystem<UAshinMenuSubsystem>();
	}

	UAshinCombatComponent* Combat(ULocalPlayer& Player)
	{
		const APlayerController* Controller = Player.GetPlayerController(nullptr);
		const APawn* Pawn = Controller ? Controller->GetPawn() : nullptr;
		return Pawn ? Pawn->FindComponentByClass<UAshinCombatComponent>() : nullptr;
	}

	/** Combat screen with the staff and the roll learned, and right after a hit if asked. */
	void OpenFight(ULocalPlayer& Player, bool bHit)
	{
		Ui(Player).ClosePage();
		UAshinCombatComponent* Hero = Combat(Player);
		if (!Hero)
		{
			UE_LOG(LogAshin, Error, TEXT("Ashin.UiShots: no hero, so no combat screen. Start it without another game mode."));
			return;
		}
		UAshinProgressSubsystem* Progress = Player.GetGameInstance()->GetSubsystem<UAshinProgressSubsystem>();
		Progress->AddFact(FGameplayTag::RequestGameplayTag(TEXT("act1.item.staff")));
		Progress->AddFact(FGameplayTag::RequestGameplayTag(TEXT("act1.ability.roll")));
		Hero->SetInCombat(true);
		Ui(Player).AttachHero(Hero);
		if (bHit)
		{
			Hero->ReceiveAttack(Hero->GetOwner()->GetActorLocation().X + 100.0f);
			// The mark of a fresh hit lasts under a second of game time: hold it for the picture.
			Player.GetPlayerController(nullptr)->SetPause(true);
		}
	}

	/** Shows the sling prompt with the hero's own keys. */
	void OpenPrompt(ULocalPlayer& Player, ECommonInputType Device)
	{
		Ui(Player).ClosePage();
		Ui(Player).HideSubtitle();
		Player.GetPlayerController(nullptr)->SetPause(false);
		if (UAshinCombatComponent* Hero = Combat(Player))
		{
			Hero->SetInCombat(false);
		}
		UAshinInputSubsystem* Input = Player.GetSubsystem<UAshinInputSubsystem>();
		Input->SetGameplayInputEnabled(true);
		UCommonInputSubsystem::Get(&Player)->SetCurrentInputType(Device);

		// Both prompts stay on the screen: the first one must follow the second device.
		static int32 Count = 0;
		UAshinInputPrompt* Prompt = CreateWidget<UAshinInputPrompt>(Player.GetPlayerController(nullptr), UAshinInputPrompt::StaticClass());
		Prompt->SetAction(Input->GetActions()->Sling, AshinUiText::Get(TEXT("prompt.sling")));
		Prompt->SetPositionInViewport(FVector2D(100.0, 100.0 + 120.0 * Count++), /*bRemoveDPIScale=*/false);
		Prompt->AddToViewport();
	}

	UAshinJournalSubsystem& Journal(ULocalPlayer& Player)
	{
		return *Player.GetSubsystem<UAshinJournalSubsystem>();
	}

	/** Opens every entry of the book, so that the longest pages are in the pictures. */
	void OpenAllCards(ULocalPlayer& Player)
	{
		UAshinProgressSubsystem* Progress = Player.GetGameInstance()->GetSubsystem<UAshinProgressSubsystem>();
		for (const FAshinCard& Card : AshinCardCatalog::Load())
		{
			Progress->AddFact(FGameplayTag::RequestGameplayTag(FName(*Card.Fact)));
		}
	}

	/** A long line over the game. */
	void OpenSubtitle(ULocalPlayer& Player)
	{
		Player.GetPlayerController(nullptr)->SetPause(false);
		Ui(Player).ClosePage();
		for (const FAshinCard& Card : AshinCardCatalog::Load())
		{
			if (Card.Fact == TEXT("act1.card.name_on_stone"))
			{
				Ui(Player).ShowSubtitle(AshinUiText::Get(TEXT("card.") + Card.Fact), FText::FromString(Card.Short));
			}
		}
	}

	const FShot Shots[] = {
		{ TEXT("map_start_100"), 1.0f, [](ULocalPlayer& Player) { Ui(Player).ShowMapBeforeAct(Act); } },
		{ TEXT("map_start_150"), 1.5f, [](ULocalPlayer& Player) { Ui(Player).ShowMapBeforeAct(Act); } },
		{ TEXT("map_book_150"), 1.5f, [](ULocalPlayer& Player) { Ui(Player).ShowMapFromBook(Act); } },
		{ TEXT("menu_start_100"), 1.0f, [](ULocalPlayer& Player) { Menus(Player).ShowStartMenu(); } },
		{ TEXT("menu_start_150"), 1.5f, [](ULocalPlayer& Player) { Menus(Player).ShowStartMenu(); } },
		{ TEXT("menu_slots_150"), 1.5f, [](ULocalPlayer& Player) { Menus(Player).ShowNewGame(); } },
		{ TEXT("menu_pause_150"), 1.5f, [](ULocalPlayer& Player) { Ui(Player).ClosePage(); Menus(Player).TogglePause(); } },
		{ TEXT("settings_150"), 1.5f, [](ULocalPlayer& Player) { Menus(Player).ShowSettings([] {}); } },
		{ TEXT("controls_keyboard_150"), 1.5f, [](ULocalPlayer& Player) { Player.GetSubsystem<UAshinControlsMenu>()->ShowKeys(false, [] {}); } },
		{ TEXT("controls_conflict_150"), 1.5f, [](ULocalPlayer& Player) { Player.GetSubsystem<UAshinControlsMenu>()->ShowConflict(TEXT("Jump"), EKeys::LeftShift); } },
		{ TEXT("intro_card_150"), 1.5f, [](ULocalPlayer& Player) { Journal(Player).ShowIntro(Act); } },
		{ TEXT("journal_150"), 1.5f, [](ULocalPlayer& Player) { OpenAllCards(Player); Ui(Player).ClosePage(); Journal(Player).ToggleJournal(); } },
		{ TEXT("journal_creatures_150"), 1.5f, [](ULocalPlayer& Player) { Journal(Player).ShowSection(TEXT("creatures")); } },
		{ TEXT("journal_creatures_end_150"), 1.5f, [](ULocalPlayer& Player) { Journal(Player).ShowSection(TEXT("creatures"), 8); } },
		{ TEXT("journal_card_150"), 1.5f, [](ULocalPlayer& Player) { Journal(Player).ShowCard(TEXT("act1.card.name_on_stone")); } },
		{ TEXT("fight_100"), 1.0f, [](ULocalPlayer& Player) { OpenFight(Player, false); } },
		{ TEXT("fight_hit_150"), 1.5f, [](ULocalPlayer& Player) { OpenFight(Player, true); } },
		{ TEXT("subtitle_150"), 1.5f, OpenSubtitle },
		{ TEXT("prompt_keyboard_150"), 1.5f, [](ULocalPlayer& Player) { OpenPrompt(Player, ECommonInputType::MouseAndKeyboard); } },
		{ TEXT("prompt_gamepad_150"), 1.5f, [](ULocalPlayer& Player) { OpenPrompt(Player, ECommonInputType::Gamepad); } },
	};

	/** Long enough for the page to be drawn and the previous picture to be written. */
	constexpr float StepSeconds = 1.5f;

	/** Even steps open a page, odd steps take its picture. */
	bool RunStep(int32 Step)
	{
		UGameViewportClient* Viewport = GEngine->GameViewport;
		const UWorld* World = Viewport ? Viewport->GetWorld() : nullptr;
		ULocalPlayer* Player = World ? World->GetFirstLocalPlayerFromController() : nullptr;
		if (!Player || Step >= 2 * static_cast<int32>(UE_ARRAY_COUNT(Shots)))
		{
			UE_CLOG(!Player, LogAshin, Error, TEXT("Ashin.UiShots needs a running game with a player."));
			FPlatformMisc::RequestExit(/*Force=*/false);
			return false;
		}

		const FShot& Shot = Shots[Step / 2];
		if (Step % 2 == 0)
		{
			UAshinUiSettings::Get().SetTextScale(Shot.TextScale);
			Shot.Open(*Player);
		}
		else
		{
			const FString File = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir())
				/ FString::Printf(TEXT("Screenshots/AshinUI/%d_%s.png"), Viewport->Viewport->GetSizeXY().Y, Shot.Name);
			FScreenshotRequest::RequestScreenshot(File, /*bInShowUI=*/true, /*bAddFilenameSuffix=*/false);
		}
		return true;
	}

	FAutoConsoleCommand Command(
		TEXT("Ashin.UiShots"),
		TEXT("Saves pictures of the interface screens and quits."),
		FConsoleCommandDelegate::CreateLambda([]
		{
			FTSTicker::GetCoreTicker().AddTicker(
				FTickerDelegate::CreateLambda([Step = 0](float) mutable { return RunStep(Step++); }), StepSeconds);
		}));
}

#endif
