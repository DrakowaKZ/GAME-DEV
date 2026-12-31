#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "AshinSoundEventComponent.generated.h"

class UAshinSoundBank;

/**
 * Plays sounds of the owning actor by event tag.
 * PlayEvent has the signature of ABozGurd::OnSignal, so the wolf's signals bind to it directly.
 */
UCLASS(ClassGroup = (Ashin), meta = (BlueprintSpawnableComponent))
class ASHIN_API UAshinSoundEventComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UAshinSoundEventComponent();

	/** Plays one take at the owner's position. An event without a sound is logged once and skipped. */
	UFUNCTION(BlueprintCallable, Category = "Ashin|Audio")
	void PlayEvent(FGameplayTag Event);

	/** The imported Act I bank when left empty. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio")
	TObjectPtr<UAshinSoundBank> Bank;

protected:
	virtual void BeginPlay() override;

private:
	/** Last take per event, to avoid repeats. */
	TMap<FGameplayTag, int32> LastTakes;

	TSet<FGameplayTag> ReportedMissing;
};
