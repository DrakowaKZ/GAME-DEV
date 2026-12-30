// Pictures of the interface for review, without playing up to each screen:
//   UnrealEditor-Cmd.exe Ashin.uproject /Engine/Maps/Entry -game -windowed -ResX=1280 -ResY=720 -ExecCmds="Ashin.UiShots"
// Files: Saved/Screenshots/AshinUI/<height>_<screen>_<text size>.png. The game quits at the end.

#include "AshinLog.h"
#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMisc.h"
#include "Misc/Paths.h"
#include "UI/AshinUiSettings.h"
#include "UI/AshinUiSubsystem.h"
#include "UnrealClient.h"

#if !UE_BUILD_SHIPPING

namespace AshinUiShots
{
	struct FShot
	{
		bool bBeforeAct;
		float TextScale;
		const TCHAR* Name;
	};

	const FShot Shots[] = {
		{ true, 1.0f, TEXT("map_start_100") },
		{ true, 1.5f, TEXT("map_start_150") },
		{ false, 1.5f, TEXT("map_book_150") },
	};

	/** Long enough for the page to be drawn and the previous picture to be written. */
	constexpr float StepSeconds = 1.5f;

	/** Even steps open a page, odd steps take its picture. */
	bool RunStep(int32 Step)
	{
		UGameViewportClient* Viewport = GEngine->GameViewport;
		const UWorld* World = Viewport ? Viewport->GetWorld() : nullptr;
		ULocalPlayer* Player = World ? World->GetFirstLocalPlayerFromController() : nullptr;
		UAshinUiSubsystem* Ui = ULocalPlayer::GetSubsystem<UAshinUiSubsystem>(Player);
		if (!Ui || Step >= 2 * static_cast<int32>(UE_ARRAY_COUNT(Shots)))
		{
			UE_CLOG(!Ui, LogAshin, Error, TEXT("Ashin.UiShots needs a running game with a player."));
			FPlatformMisc::RequestExit(/*Force=*/false);
			return false;
		}

		const FShot& Shot = Shots[Step / 2];
		if (Step % 2 == 0)
		{
			UAshinUiSettings::Get().SetTextScale(Shot.TextScale);
			if (Shot.bBeforeAct)
			{
				Ui->ShowMapBeforeAct(TEXT("act1"));
			}
			else
			{
				Ui->ShowMapFromBook(TEXT("act1"));
			}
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
