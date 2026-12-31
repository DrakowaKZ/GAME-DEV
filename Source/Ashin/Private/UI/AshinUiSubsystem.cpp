#include "UI/AshinUiSubsystem.h"

#include "AshinLog.h"
#include "Combat/AshinCombatComponent.h"
#include "Core/Progress/AshinProgressSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "UI/AshinActMapScreen.h"
#include "UI/AshinCombatHud.h"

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
