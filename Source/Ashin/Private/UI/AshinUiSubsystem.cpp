#include "UI/AshinUiSubsystem.h"

#include "AshinLog.h"
#include "Core/Progress/AshinProgressSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "UI/AshinActMapScreen.h"

namespace AshinUiLayers
{
	/** Above the game HUD. */
	constexpr int32 Page = 100;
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
	OpenMap(Act, /*bBeforeAct=*/true);
	return IsPageOpen();
}

void UAshinUiSubsystem::ShowMapFromBook(const FString& Act)
{
	OpenMap(Act, /*bBeforeAct=*/false);
}

void UAshinUiSubsystem::OpenMap(const FString& Act, bool bBeforeAct)
{
	APlayerController* Player = GetLocalPlayer()->GetPlayerController(nullptr);
	if (!Player)
	{
		UE_LOG(LogAshin, Error, TEXT("The map of %s needs a player controller."), *Act);
		return;
	}
	CloseMap();
	MapScreen = CreateWidget<UAshinActMapScreen>(Player, UAshinActMapScreen::StaticClass());
	MapScreen->Setup(Act, bBeforeAct);
	MapScreen->OnClosed.AddUObject(this, &UAshinUiSubsystem::HandleMapClosed, Act, bBeforeAct);
	MapScreen->AddToViewport(AshinUiLayers::Page);

	bPausedHere = !Player->IsPaused() && Player->SetPause(true);
	Player->SetInputMode(FInputModeUIOnly());
	Player->SetShowMouseCursor(true);
	MapScreen->FocusButton();
}

void UAshinUiSubsystem::CloseMap()
{
	if (!MapScreen)
	{
		return;
	}
	MapScreen->RemoveFromParent();
	MapScreen = nullptr;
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
}

void UAshinUiSubsystem::HandleMapClosed(FString Act, bool bBeforeAct)
{
	CloseMap();
	if (!bBeforeAct)
	{
		return;
	}
	if (UAshinProgressSubsystem* Progress = UGameInstance::GetSubsystem<UAshinProgressSubsystem>(GetLocalPlayer()->GetGameInstance()))
	{
		Progress->AddFact(MapFact(Act));
	}
	OnActConfirmed.Broadcast(Act);
}
