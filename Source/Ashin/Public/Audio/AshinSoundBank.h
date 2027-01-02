#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "AshinSoundBank.generated.h"

class USoundBase;

/** One game event and the takes that may be played for it. */
USTRUCT(BlueprintType)
struct ASHIN_API FAshinSoundEvent
{
	GENERATED_BODY()

	/** Exact event tag, for example audio.ashin.jump or companion.signal.danger. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	FGameplayTag Event;

	/** Takes of the same sound. The same one is not played twice in a row. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	TArray<TObjectPtr<USoundBase>> Takes;
};

/** Maps game events to sounds, so that code never names a sound file. */
UCLASS(BlueprintType)
class ASHIN_API UAshinSoundBank : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	TArray<FAshinSoundEvent> Events;

	/** The imported Act I bank, or null when tools/import/import_act1_audio.py has not been run. */
	static UAshinSoundBank* LoadAct1();

	/** Plays an interface sound, also while the game is paused. A missing event is silent. */
	void PlayInterface(const UObject* WorldContext, FGameplayTag Event) const;

	/** The entry for exactly this tag, or null. */
	const FAshinSoundEvent* FindEvent(FGameplayTag Event) const;

	/**
	 * Index of the take to play, or INDEX_NONE when there are none.
	 * Random01 is in [0, 1]. With two or more takes the result differs from LastTake.
	 */
	static int32 PickTake(int32 TakeCount, int32 LastTake, float Random01);
};
