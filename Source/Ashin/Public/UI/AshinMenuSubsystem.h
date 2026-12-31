#pragma once

#include "CoreMinimal.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "UI/AshinMenuPage.h"
#include "AshinMenuSubsystem.generated.h"

struct FAshinSlotInfo;

/** Start menu and pause: what the buttons do. The look is in UAshinMenuPage. */
UCLASS()
class ASHIN_API UAshinMenuSubsystem : public ULocalPlayerSubsystem
{
	GENERATED_BODY()

public:
	/** Shows the start menu. AAshinMenuGameMode calls it. */
	UFUNCTION(BlueprintCallable, Category = "Ashin|UI")
	void ShowStartMenu();

	/** For the pause button: opens the pause, or closes it. Does nothing over another page. */
	UFUNCTION(BlueprintCallable, Category = "Ashin|UI")
	void TogglePause();

	/**
	 * Call when the player takes control of the hero in a level; the hero does it. Applies the assist mode
	 * and, in a game from a slot, shows the act map and the introduction cards that were not shown yet.
	 */
	void HandleHeroReady();

	/** Text size, assist mode, subtitles and voice volume. Leaving the page calls Return. */
	void ShowSettings(TFunction<void()> Return, int32 FocusedItem = 0);

	/** Next voice volume: 100, 75, 50, 25, 0, then 100 again. */
	static float NextVolume(float Volume);

	/** Slots to begin a new game in. */
	void ShowNewGame();

	/** Level of a scene: act1.scene03 is /Game/Ashin/Maps/Act1/L_Act1_03. No scene means the first one. */
	static FString LevelForScene(const FString& Scene);

	/** Line of the slot list. */
	static FText SlotLabel(int32 Slot, const FAshinSlotInfo& Info);

private:
	void ShowPause(int32 FocusedItem);
	void ShowStart(int32 FocusedItem);
	void AskToReplace(int32 Slot);
	void Begin(int32 Slot);
	void Continue(int32 Slot);
	void OpenCurrentLevel();

	/** Saves and leaves. If the disk refuses, asks before losing the changes. */
	void Leave(TFunction<void()> Exit);
	void OpenStartLevel();
	void Quit();

	void Open(FAshinMenuContent Content, int32 FocusedItem = 0);
	void CloseMenu();

	void OpenAct();
	void ApplyAssist() const;

	UFUNCTION()
	void HandleActConfirmed(FString Act);

	/** The pause page, to tell it from other pages on the screen. */
	TWeakObjectPtr<const UAshinPage> PausePage;
};
