#include "UI/AshinUiSubsystem.h"

#include "AshinLog.h"
#include "Combat/AshinCombatComponent.h"
#include "Core/Progress/AshinProgressSubsystem.h"
#include "Engine/DataTable.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "Misc/PackageName.h"
#include "UI/AshinActMapScreen.h"
#include "UI/AshinCombatHud.h"
#include "UI/AshinSubtitle.h"
#include "UI/AshinUiSettings.h"

namespace AshinUiLayers
{
	/** Above the game HUD. */
	constexpr int32 Page = 100;

	/** Above the game HUD, under the pages. */
	constexpr int32 Subtitle = 10;
}

FGameplayTag UAshinUiSubsystem::MapFact(const FString& Act)
{
	return FGameplayTag::RequestGameplayTag(FName(*(Act + TEXT(".map"))), /*ErrorIfNotFound=*/false);
}

bool UAshinUiSubsystem::NeedsMap(const FAshinChapterProgress& Progress, const FString& Act)
{
	const FGameplayTag Fact = MapFact(Act);
	return Fact.IsValid() && !Progress.HasFact(Fact);
}

bool UAshinUiSubsystem::ShowMapBeforeAct(const FString& Act)
{
	const UAshinProgressSubsystem* Progress = UGameInstance::GetSubsystem<UAshinProgressSubsystem>(GetLocalPlayer()->GetGameInstance());
	if (!Progress || !NeedsMap(Progress->GetSnapshot(), Act))
	{
		return false;
	}
	OpenMap(Act, /*bBeforeAct=*/true, [this, Act] { ConfirmAct(Act); });
	return IsPageOpen();
}

void UAshinUiSubsystem::ShowMapFromBook(const FString& Act)
{
	OpenBookMap(Act, [this] { ClosePage(); });
}

UAshinPage* UAshinUiSubsystem::OpenBookMap(const FString& Act, TFunction<void()> Back)
{
	OpenMap(Act, /*bBeforeAct=*/false, MoveTemp(Back));
	return Page;
}

void UAshinUiSubsystem::OpenMap(const FString& Act, bool bBeforeAct, TFunction<void()> OnButton)
{
	APlayerController* Player = GetLocalPlayer()->GetPlayerController(nullptr);
	if (!Player)
	{
		UE_LOG(LogAshin, Error, TEXT("The map of %s needs a player controller."), *Act);
		return;
	}
	UAshinActMapScreen* Map = CreateWidget<UAshinActMapScreen>(Player, UAshinActMapScreen::StaticClass());
	Map->Setup(Act, bBeforeAct);
	Map->OnClosed.AddWeakLambda(this, MoveTemp(OnButton));
	OpenPage(Map);
}

void UAshinUiSubsystem::OpenPage(UAshinPage* NewPage)
{
	StopPageLine();
	const bool bReplaces = Page != nullptr;
	if (bReplaces)
	{
		Page->RemoveFromParent();
	}
	Page = NewPage;
	Page->AddToViewport(AshinUiLayers::Page);

	if (!bReplaces)
	{
		APlayerController* Player = Page->GetOwningPlayer();
		bPausedHere = !Player->IsPaused() && Player->SetPause(true);
	}
	Page->TakeInput();
}

void UAshinUiSubsystem::ClosePage()
{
	if (!Page)
	{
		return;
	}
	StopPageLine();
	Page->RemoveFromParent();
	Page = nullptr;
	if (APlayerController* Player = GetLocalPlayer()->GetPlayerController(nullptr))
	{
		if (bPausedHere)
		{
			Player->SetPause(false);
		}
		Player->SetInputMode(FInputModeGameOnly());
		Player->SetShowMouseCursor(false);
	}
	bPausedHere = false;
	// The page may have changed the text size: draw the combat screen again.
	AttachHero(Hero.Get());
}

void UAshinUiSubsystem::AttachHero(UAshinCombatComponent* InHero)
{
	if (CombatHud)
	{
		CombatHud->RemoveFromParent();
		CombatHud = nullptr;
	}
	Hero = InHero;
	APlayerController* Player = GetLocalPlayer()->GetPlayerController(nullptr);
	if (InHero && Player)
	{
		CombatHud = CreateWidget<UAshinCombatHud>(Player, UAshinCombatHud::StaticClass());
		CombatHud->Setup(*InHero);
		CombatHud->AddToViewport();
	}
	if (UAshinVoiceSubsystem* Voice = GetVoice())
	{
		Voice->OnLineStarted.AddUniqueDynamic(this, &UAshinUiSubsystem::HandleLineStarted);
		Voice->OnLineEnded.AddUniqueDynamic(this, &UAshinUiSubsystem::HandleLineEnded);
	}
}

UAshinVoiceSubsystem* UAshinUiSubsystem::GetVoice() const
{
	return UGameInstance::GetSubsystem<UAshinVoiceSubsystem>(GetLocalPlayer()->GetGameInstance());
}

bool UAshinUiSubsystem::CanSpeak(FName Line)
{
	const TCHAR* Package = TEXT("/Game/Ashin/Audio/DT_Act1Voice");
	if (!VoiceTable && FPackageName::DoesPackageExist(Package))
	{
		VoiceTable = LoadObject<UDataTable>(nullptr, Package);
	}
	return VoiceTable && VoiceTable->GetRowMap().Contains(Line);
}

void UAshinUiSubsystem::SpeakOnPage(FName Line)
{
	UAshinVoiceSubsystem* Voice = GetVoice();
	if (!Voice || !CanSpeak(Line))
	{
		return;
	}
	FDataTableRowHandle Row;
	Row.DataTable = VoiceTable;
	Row.RowName = Line;
	// Before the call: it reports the start at once.
	PageLine = Line;
	Voice->PlayLine(Row);
}

void UAshinUiSubsystem::StopPageLine()
{
	// A line of the game that waits for the end of the pause is left alone.
	UAshinVoiceSubsystem* Voice = GetVoice();
	if (Voice && !PageLine.IsNone() && Voice->GetCurrentLine() == PageLine)
	{
		Voice->SkipLine();
	}
	PageLine = NAME_None;
}

void UAshinUiSubsystem::HandleLineStarted(FName LineId, const FAshinVoiceLine& Line)
{
	HideSubtitle();
	// The page already shows the text it reads.
	if (LineId != PageLine && UAshinUiSettings::Get().AreSubtitlesOn())
	{
		ShowSubtitle(Line.Speaker, Line.Text);
	}
}

void UAshinUiSubsystem::HandleLineEnded(FName LineId)
{
	HideSubtitle();
	PageLine = NAME_None;
}

void UAshinUiSubsystem::ShowSubtitle(const FText& Speaker, const FText& Text)
{
	HideSubtitle();
	if (APlayerController* Player = GetLocalPlayer()->GetPlayerController(nullptr))
	{
		Subtitle = CreateWidget<UAshinSubtitle>(Player, UAshinSubtitle::StaticClass());
		Subtitle->Setup(Speaker, Text);
		Subtitle->AddToViewport(AshinUiLayers::Subtitle);
	}
}

void UAshinUiSubsystem::HideSubtitle()
{
	if (Subtitle)
	{
		Subtitle->RemoveFromParent();
		Subtitle = nullptr;
	}
}

void UAshinUiSubsystem::ConfirmAct(const FString& Act)
{
	ClosePage();
	if (UAshinProgressSubsystem* Progress = UGameInstance::GetSubsystem<UAshinProgressSubsystem>(GetLocalPlayer()->GetGameInstance()))
	{
		Progress->AddFact(MapFact(Act));
	}
	OnActConfirmed.Broadcast(Act);
}
