// Pictures of the interface for review, without playing up to each screen:
//   UnrealEditor-Cmd.exe Ashin.uproject /Engine/Maps/Entry -game -windowed -ResX=1280 -ResY=720 -ExecCmds="Ashin.UiShots"
// Files: Saved/Screenshots/AshinUI/<height>_<screen>_<text size>.png. The game quits at the end.

#include "AshinLog.h"
#include "CommonInputSubsystem.h"
#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMisc.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Misc/Paths.h"
#include "UI/AshinInputPrompt.h"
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

	/** Shows the sling prompt with its own keys: the real ones belong to the hero. */
	void OpenPrompt(ULocalPlayer& Player, ECommonInputType Device)
	{
		Ui(Player).ClosePage();
		UInputAction* Sling = NewObject<UInputAction>(&Player);
		UInputMappingContext* Keys = NewObject<UInputMappingContext>(&Player);
		Keys->MapKey(Sling, EKeys::R);
		Keys->MapKey(Sling, EKeys::Gamepad_RightTrigger);
		Player.GetSubsystem<UEnhancedInputLocalPlayerSubsystem>()->AddMappingContext(Keys, 0);
		UCommonInputSubsystem::Get(&Player)->SetCurrentInputType(Device);

		// Both prompts stay on the screen: the first one must follow the second device.
		static int32 Count = 0;
		UAshinInputPrompt* Prompt = CreateWidget<UAshinInputPrompt>(Player.GetPlayerController(nullptr), UAshinInputPrompt::StaticClass());
		Prompt->SetAction(Sling, AshinUiText::Get(TEXT("prompt.sling")));
		Prompt->SetPositionInViewport(FVector2D(100.0, 100.0 + 120.0 * Count++), /*bRemoveDPIScale=*/false);
		Prompt->AddToViewport();
	}

	const FShot Shots[] = {
		{ TEXT("map_start_100"), 1.0f, [](ULocalPlayer& Player) { Ui(Player).ShowMapBeforeAct(Act); } },
		{ TEXT("map_start_150"), 1.5f, [](ULocalPlayer& Player) { Ui(Player).ShowMapBeforeAct(Act); } },
		{ TEXT("map_book_150"), 1.5f, [](ULocalPlayer& Player) { Ui(Player).ShowMapFromBook(Act); } },
		{ TEXT("menu_start_100"), 1.0f, [](ULocalPlayer& Player) { Menus(Player).ShowStartMenu(); } },
		{ TEXT("menu_start_150"), 1.5f, [](ULocalPlayer& Player) { Menus(Player).ShowStartMenu(); } },
		{ TEXT("menu_slots_150"), 1.5f, [](ULocalPlayer& Player) { Menus(Player).ShowNewGame(); } },
		{ TEXT("menu_pause_150"), 1.5f, [](ULocalPlayer& Player) { Ui(Player).ClosePage(); Menus(Player).TogglePause(); } },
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
