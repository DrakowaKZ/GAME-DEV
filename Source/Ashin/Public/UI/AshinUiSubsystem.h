#pragma once

#include "Audio/AshinVoiceSubsystem.h"
#include "Core/Progress/AshinChapterProgress.h"
#include "CoreMinimal.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "AshinUiSubsystem.generated.h"

class UAshinCombatComponent;
class UAshinCombatHud;
class UAshinPage;
class UAshinSubtitle;
class UDataTable;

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

	/** Shows an open map over the book; its button calls Back. Returns the page, or null if it could not open. */
	UAshinPage* OpenBookMap(const FString& Act, TFunction<void()> Back);

	/** True while a full-screen page is open. */
	UFUNCTION(BlueprintPure, Category = "Ashin|UI")
	bool IsPageOpen() const { return Page != nullptr; }

	/** Shows a page over the game and pauses it. Replaces the page that is open. */
	void OpenPage(UAshinPage* NewPage);

	/** Page on the screen, or null. */
	const UAshinPage* GetPage() const { return Page; }

	/** Closes the page and returns to the game. */
	void ClosePage();

	/** Shows this hero's health during fights. The hero calls it when the player takes control. */
	void AttachHero(UAshinCombatComponent* InHero);

	/** True if this line can be spoken: it is in the voice table and the sounds are installed. */
	bool CanSpeak(FName Line);

	/** Reads a line aloud over the open page, without a subtitle. Another page or closing this one stops it. */
	void SpeakOnPage(FName Line);

	/** Shows a subtitle in place of the previous one. Voice lines during play do it by themselves. */
	void ShowSubtitle(const FText& Speaker, const FText& Text);
	void HideSubtitle();

	/** Fired once after "Начать акт". */
	UPROPERTY(BlueprintAssignable, Category = "Ashin|UI")
	FAshinOnActConfirmed OnActConfirmed;

	/** Fact recorded by "Начать акт", for example act1.map. Invalid for an unknown act. */
	static FGameplayTag MapFact(const FString& Act);

	/** True until the map of this act is confirmed. A replay starts without the fact and shows it again. */
	static bool NeedsMap(const FAshinChapterProgress& Progress, const FString& Act);

private:
	void OpenMap(const FString& Act, bool bBeforeAct, TFunction<void()> OnButton);
	void ConfirmAct(const FString& Act);
	UAshinVoiceSubsystem* GetVoice() const;
	void StopPageLine();

	UFUNCTION()
	void HandleLineStarted(FName LineId, const FAshinVoiceLine& Line);

	UFUNCTION()
	void HandleLineEnded(FName LineId);

	UPROPERTY()
	TObjectPtr<UAshinSubtitle> Subtitle;

	UPROPERTY()
	TObjectPtr<UDataTable> VoiceTable;

	/** Line started by SpeakOnPage and not ended yet. */
	FName PageLine;

	UPROPERTY()
	TObjectPtr<UAshinPage> Page;

	UPROPERTY()
	TObjectPtr<UAshinCombatHud> CombatHud;

	TWeakObjectPtr<UAshinCombatComponent> Hero;

	/** True when this subsystem paused the game, not somebody before it. */
	bool bPausedHere = false;
};
