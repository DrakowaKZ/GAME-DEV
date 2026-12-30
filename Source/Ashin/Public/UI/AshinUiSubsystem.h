#pragma once

#include "Core/Progress/AshinChapterProgress.h"
#include "CoreMinimal.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "AshinUiSubsystem.generated.h"

class UAshinActMapScreen;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAshinOnActConfirmed, FString, Act);

/** Opens full-screen pages for the local player and pauses the game under them. */
UCLASS()
class ASHIN_API UAshinUiSubsystem : public ULocalPlayerSubsystem
{
	GENERATED_BODY()

public:
	/**
	 * Call when the level of an act is ready, before its intro. Shows the map if this session has
	 * not confirmed it yet and returns true: start the intro on OnActConfirmed. Returns false when
	 * the act is already under way and play can go on at once.
	 */
	UFUNCTION(BlueprintCallable, Category = "Ashin|UI")
	bool ShowMapBeforeAct(const FString& Act);

	/** Shows an open map from the book of routes and returns to the same place. */
	UFUNCTION(BlueprintCallable, Category = "Ashin|UI")
	void ShowMapFromBook(const FString& Act);

	/** True while a full-screen page is open. */
	UFUNCTION(BlueprintPure, Category = "Ashin|UI")
	bool IsPageOpen() const { return MapScreen != nullptr; }

	/** Fired once after "Начать акт". */
	UPROPERTY(BlueprintAssignable, Category = "Ashin|UI")
	FAshinOnActConfirmed OnActConfirmed;

	/** Fact recorded by "Начать акт", for example act1.map. Invalid for an unknown act. */
	static FGameplayTag MapFact(const FString& Act);

	/** True until the map of this act is confirmed. A replay starts without the fact and shows it again. */
	static bool NeedsMap(const FAshinChapterProgress& Progress, const FString& Act);

private:
	void OpenMap(const FString& Act, bool bBeforeAct);
	void CloseMap();
	void HandleMapClosed(FString Act, bool bBeforeAct);

	UPROPERTY()
	TObjectPtr<UAshinActMapScreen> MapScreen;

	/** True when this subsystem paused the game, not somebody before it. */
	bool bPausedHere = false;
};
