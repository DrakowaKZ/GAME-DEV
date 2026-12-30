#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "AshinChapterProgress.generated.h"

/**
 * Snapshot of one chapter playthrough. The only record of what the player has done:
 * gameplay, UI and saves all read it instead of keeping their own copies.
 * Spec: section 4, "Состояние и сохранение".
 */
USTRUCT(BlueprintType)
struct ASHIN_API FAshinChapterProgress
{
	GENERATED_BODY()

	/** Last checkpoint reached, for example act1.cp2. Empty before the first one. */
	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Ashin|Progress")
	FGameplayTag Checkpoint;

	/** Everything completed or obtained: items, abilities, encounters, tasks, cards. */
	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Ashin|Progress")
	FGameplayTagContainer Facts;

	/** Records a fact. Returns true only the first time, so a repeated event grants nothing twice. */
	bool AddFact(const FGameplayTag& Fact);

	/** True when exactly this fact is recorded. A parent tag does not match. */
	bool HasFact(const FGameplayTag& Fact) const;

	/** Moves the restore point. Returns false for an invalid tag or the current checkpoint. */
	bool SetCheckpoint(const FGameplayTag& NewCheckpoint);
};
