#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Core/Save/AshinCampaignSave.h"
#include "Core/Save/AshinSaveStorage.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "AshinSaveSubsystem.generated.h"

class UAshinProgressSubsystem;

/** What the slot menu shows for a slot. */
UENUM(BlueprintType)
enum class EAshinSlotState : uint8
{
	Empty,
	Ready,
	/** Ready, but one of the two copies was damaged. */
	Recovered,
	/** No copy can be read. Offer another slot; the files stay until the player deletes them. */
	Unreadable,
	/** Written by a newer version of the game. */
	NewerFormat
};

/** One row of the slot menu. */
USTRUCT(BlueprintType)
struct ASHIN_API FAshinSlotInfo
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Ashin|Save")
	EAshinSlotState State = EAshinSlotState::Empty;

	/** Scene and checkpoint of the main route. */
	UPROPERTY(BlueprintReadOnly, Category = "Ashin|Save")
	FGameplayTag Scene;

	UPROPERTY(BlueprintReadOnly, Category = "Ashin|Save")
	FGameplayTag Checkpoint;

	/** UTC. */
	UPROPERTY(BlueprintReadOnly, Category = "Ashin|Save")
	FDateTime SavedAt = FDateTime(0);
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAshinOnSaveFinished, bool, bSucceeded);

/**
 * Writes progress to the disk. Gameplay does not call it: every new fact, scene and checkpoint in
 * UAshinProgressSubsystem is saved on the next frame, so events of one frame form one record.
 * Slots are numbered from 1.
 */
UCLASS(Config = Game)
class ASHIN_API UAshinSaveSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Number of slots in the menu. */
	UFUNCTION(BlueprintPure, Category = "Ashin|Save")
	int32 GetSlotCount() const { return SlotCount; }

	/** Reads a slot without loading it. */
	UFUNCTION(BlueprintCallable, Category = "Ashin|Save")
	FAshinSlotInfo GetSlotInfo(int32 Slot) const;

	/** Slot being played, or 0 when the level was opened without one. */
	UFUNCTION(BlueprintPure, Category = "Ashin|Save")
	int32 GetCurrentSlot() const { return CurrentSlot; }

	/** Slot for the "Continue" button: the most recently saved one, or 0 when there is none. */
	UFUNCTION(BlueprintCallable, Category = "Ashin|Save")
	int32 GetLatestSlot() const;

	/** Starts from the beginning. Refuses a slot that is not empty: call DeleteSlot first. */
	UFUNCTION(BlueprintCallable, Category = "Ashin|Save")
	bool StartNewCampaign(int32 Slot);

	/** Loads a slot and returns to its main route. */
	UFUNCTION(BlueprintCallable, Category = "Ashin|Save")
	bool ContinueCampaign(int32 Slot);

	/** Permanently removes a slot. Ask the player first. */
	UFUNCTION(BlueprintCallable, Category = "Ashin|Save")
	bool DeleteSlot(int32 Slot);

	/** True when the main route of the current slot has finished this act (act1, act2...). */
	UFUNCTION(BlueprintPure, Category = "Ashin|Save")
	bool CanReplay(const FString& Act) const;

	/** Starts an act again as a separate session. The main route keeps its place. */
	UFUNCTION(BlueprintCallable, Category = "Ashin|Save")
	bool StartReplay(const FString& Act);

	/** Returns to an unfinished replay. */
	UFUNCTION(BlueprintCallable, Category = "Ashin|Save")
	bool ResumeReplay();

	/** Saves the replay and returns to the main route. */
	UFUNCTION(BlueprintCallable, Category = "Ashin|Save")
	bool LeaveReplay();

	/** True while the current session is a replay. */
	UFUNCTION(BlueprintPure, Category = "Ashin|Save")
	bool IsReplaying() const { return bReplaying; }

	/** True when the journal of the main route or of this session has the card. */
	UFUNCTION(BlueprintPure, Category = "Ashin|Save")
	bool IsCardOpen(FGameplayTag Card) const;

	/** Writes waiting changes now. Returns false if the disk refused; they stay waiting. */
	UFUNCTION(BlueprintCallable, Category = "Ashin|Save")
	bool SaveNow();

	/** Fired after every attempt to write. On false, tell the player that progress is not saved. */
	UPROPERTY(BlueprintAssignable, Category = "Ashin|Save")
	FAshinOnSaveFinished OnSaveFinished;

protected:
	/** The spec does not fix the number; change it in DefaultGame.ini. */
	UPROPERTY(Config)
	int32 SlotCount = 3;

private:
	UFUNCTION()
	void HandleProgressTag(FGameplayTag Tag);

	bool IsSlotNumber(int32 Slot) const;
	EAshinSlotState ReadSlot(int32 Slot, UAshinCampaignSave*& OutSave) const;
	bool WriteRecord();
	void RequestSave();
	bool FlushOnTick(float DeltaTime);
	void EnterSession(bool bReplay);

	UPROPERTY()
	TObjectPtr<UAshinProgressSubsystem> Progress;

	UPROPERTY()
	FAshinCampaignRecord Record;

	mutable FAshinPlatformSaveStorage Storage;
	FTSTicker::FDelegateHandle PendingSave;

	/** 0 when no slot is loaded; nothing is written then. */
	int32 CurrentSlot = 0;
	bool bReplaying = false;
	bool bDirty = false;
};
