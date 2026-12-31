#pragma once

#include "Audio/AshinMotionSounds.h"
#include "Audio/AshinSoundEventComponent.h"
#include "Combat/AshinCombatTypes.h"
#include "CoreMinimal.h"
#include "AshinHeroSoundComponent.generated.h"

class AAshinCharacter;

/**
 * Sounds of the hero: steps, jumps, the staff, hits, found items and checkpoints, and the wind and birds around him.
 * Only listens: movement, combat and progress do not know about it.
 */
UCLASS()
class ASHIN_API UAshinHeroSoundComponent : public UAshinSoundEventComponent
{
	GENERATED_BODY()

public:
	UAshinHeroSoundComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void BeginPlay() override;

	/** Loops heard everywhere in the scene. Local ones, such as a fire or a river, belong to the level. */
	UPROPERTY(EditDefaultsOnly, Category = "Audio")
	TArray<FName> Ambience = { TEXT("audio.ambient.wind"), TEXT("audio.ambient.birds") };

	UPROPERTY(EditDefaultsOnly, Category = "Audio", meta = (ClampMin = "0", ClampMax = "1"))
	float AmbienceVolume = 0.4f;

	/** Ground without a step tag. An actor names another ground with an actor tag, for example audio.ashin.step.wood. */
	UPROPERTY(EditDefaultsOnly, Category = "Audio")
	FName DefaultStep = TEXT("audio.ashin.step.grass");

private:
	UFUNCTION()
	void OnStaffStarted();
	UFUNCTION()
	void OnStrikeLanded(EAshinHitResult Result, FVector Location);
	UFUNCTION()
	void OnHurt(int32 KnockbackDirection);
	UFUNCTION()
	void OnFactAdded(FGameplayTag Fact);
	UFUNCTION()
	void OnCheckpointReached(FGameplayTag Checkpoint);
	void OnRollStarted();

	void PlayNamed(FName Event);
	void StartAmbience() const;
	FName FindStep(const AAshinCharacter& Hero) const;

	FAshinMotionSounds Motion;
};
