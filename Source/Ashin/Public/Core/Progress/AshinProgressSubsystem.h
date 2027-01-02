#pragma once

#include "CoreMinimal.h"
#include "Core/Progress/AshinChapterProgress.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "AshinProgressSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAshinOnFactAdded, FGameplayTag, Fact);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAshinOnCheckpointReached, FGameplayTag, Checkpoint);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAshinOnSceneEntered, FGameplayTag, Scene);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FAshinOnProgressRestored);

/**
 * Holds the current chapter progress across level loads and announces changes.
 * It does not touch the disk: the save system reads GetSnapshot and calls RestoreSnapshot.
 */
UCLASS()
class ASHIN_API UAshinProgressSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** Records a fact and broadcasts OnFactAdded. Returns false if it was already recorded. */
	UFUNCTION(BlueprintCallable, Category = "Ashin|Progress")
	bool AddFact(FGameplayTag Fact);

	/** True when exactly this fact is recorded. */
	UFUNCTION(BlueprintPure, Category = "Ashin|Progress")
	bool HasFact(FGameplayTag Fact) const;

	/** Moves the restore point and broadcasts OnCheckpointReached if it changed. */
	UFUNCTION(BlueprintCallable, Category = "Ashin|Progress")
	bool ReachCheckpoint(FGameplayTag Checkpoint);

	/** Records that the player is in another scene and broadcasts OnSceneEntered if it changed. */
	UFUNCTION(BlueprintCallable, Category = "Ashin|Progress")
	bool EnterScene(FGameplayTag Scene);

	/** Remembers a safe place. Not an event: it reaches the disk with the next saved change. */
	UFUNCTION(BlueprintCallable, Category = "Ashin|Progress")
	void SetSafeLocation(FVector Location);

	/** Copy of the current progress, for saving. */
	UFUNCTION(BlueprintPure, Category = "Ashin|Progress")
	FAshinChapterProgress GetSnapshot() const;

	/** Replaces the progress, for loading or replaying a chapter. Broadcasts OnProgressRestored only. */
	UFUNCTION(BlueprintCallable, Category = "Ashin|Progress")
	void RestoreSnapshot(const FAshinChapterProgress& Snapshot);

	/** Fired once per newly recorded fact. */
	UPROPERTY(BlueprintAssignable, Category = "Ashin|Progress")
	FAshinOnFactAdded OnFactAdded;

	/** Fired when the restore point changes. */
	UPROPERTY(BlueprintAssignable, Category = "Ashin|Progress")
	FAshinOnCheckpointReached OnCheckpointReached;

	/** Fired when the player moves to another scene. */
	UPROPERTY(BlueprintAssignable, Category = "Ashin|Progress")
	FAshinOnSceneEntered OnSceneEntered;

	/** Fired after the whole state was replaced; listeners re-read what they need. */
	UPROPERTY(BlueprintAssignable, Category = "Ashin|Progress")
	FAshinOnProgressRestored OnProgressRestored;

private:
	UPROPERTY()
	FAshinChapterProgress Progress;
};
