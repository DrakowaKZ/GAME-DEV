#pragma once

#include "CoreMinimal.h"
#include "Core/Progress/AshinChapterProgress.h"
#include "GameFramework/SaveGame.h"
#include "AshinCampaignSave.generated.h"

/**
 * Everything one save slot holds: the main route and, separately, the act being replayed.
 * Both live in one record, so a card found during a replay cannot be saved in only one of them.
 */
USTRUCT(BlueprintType)
struct ASHIN_API FAshinCampaignRecord
{
	GENERATED_BODY()

	/** Main route. "Continue" always returns here. */
	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Ashin|Save")
	FAshinChapterProgress Campaign;

	/** State of the replayed act. Meaningful only when bReplayStarted is set. */
	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Ashin|Save")
	FAshinChapterProgress Replay;

	/** True when there is a replay to return to. */
	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Ashin|Save")
	bool bReplayStarted = false;

	/** Stores the main route. */
	void CaptureCampaign(const FAshinChapterProgress& Progress);

	/** Stores the replay and adds its journal cards to the main route. Nothing else there changes. */
	void CaptureReplay(const FAshinChapterProgress& Progress);

	/** True when the main route has finished this act, for example act1. */
	bool CanReplay(const FString& Act) const;

	/** Resets the replay to the start of an act, keeping what the hero brought from earlier acts. */
	void BeginReplay(const FString& Act);

	/** Journal cards are tagged <act>.card.<name>. */
	static bool IsCard(const FString& Fact);

	/** True when a fact belongs to an act before the given one: act1 facts are kept when replaying act2. */
	static bool IsFromEarlierAct(const FString& Fact, const FString& Act);
};

/** The object the engine turns into bytes. See UAshinSaveSubsystem for the rules around it. */
UCLASS()
class ASHIN_API UAshinCampaignSave : public USaveGame
{
	GENERATED_BODY()

public:
	/** Raise when old records need converting, and convert them in UAshinSaveSubsystem::ReadSlot. */
	static constexpr int32 CurrentFormat = 1;

	/** Format the record was written in. 0 means the field was never written. */
	UPROPERTY(SaveGame)
	int32 Format = 0;

	/** When the record was written, UTC. */
	UPROPERTY(SaveGame)
	FDateTime SavedAt = FDateTime(0);

	UPROPERTY(SaveGame)
	FAshinCampaignRecord Record;
};
