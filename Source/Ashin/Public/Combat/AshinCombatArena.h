#pragma once

#include "CoreMinimal.h"
#include "Combat/AshinEncounterState.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "AshinCombatArena.generated.h"

class AAshinEnemy;
class UArrowComponent;
class UAshinCombatComponent;
class UAshinProgressSubsystem;
class UBoxComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FAshinOnCombatStarted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAshinOnCombatEnded, bool, bVictory);

/**
 * One encounter on a level: the zone, its enemy and the safe point for another attempt.
 * Place the zone so that Ashin has room to prepare outside it, and the safe point outside the zone.
 */
UCLASS()
class ASHIN_API AAshinCombatArena : public AActor
{
	GENERATED_BODY()

public:
	AAshinCombatArena();

	virtual void Tick(float DeltaSeconds) override;
	virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;
	virtual void NotifyActorEndOverlap(AActor* OtherActor) override;

	/** Brings the hero to the safe point with full health and resets the enemy. Call it when Ashin falls during a fight. */
	UFUNCTION(BlueprintCallable, Category = "Ashin|Combat")
	void RestartAttempt();

	/** Assist mode from the settings. Changes the enemy's next attack, not the current one. */
	UFUNCTION(BlueprintCallable, Category = "Ashin|Combat")
	void SetAssistMode(bool bInAssist);

	/** For Boz Gurd, music and the camera. */
	UPROPERTY(BlueprintAssignable, Category = "Ashin|Combat")
	FAshinOnCombatStarted OnCombatStarted;

	/** Fired on a victory, on leaving the zone and on a new attempt. */
	UPROPERTY(BlueprintAssignable, Category = "Ashin|Combat")
	FAshinOnCombatEnded OnCombatEnded;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ashin|Combat")
	TObjectPtr<UBoxComponent> Zone;

	/** Where Ashin's centre returns after a defeat. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ashin|Combat")
	TObjectPtr<UArrowComponent> SafePoint;

	UPROPERTY(EditInstanceOnly, Category = "Ashin|Combat")
	TObjectPtr<AAshinEnemy> Enemy;

	/** Recorded in the chapter progress on victory. */
	UPROPERTY(EditInstanceOnly, Category = "Ashin|Combat", meta = (Categories = "act1.encounter"))
	FGameplayTag EncounterTag;

	/** Time for the hit reaction before the return. Spec: the return takes at most 2 s. */
	UPROPERTY(EditDefaultsOnly, Category = "Ashin|Combat", meta = (ClampMin = 0, ClampMax = 2))
	float DefeatReactionSeconds = 0.8f;

private:
	UFUNCTION()
	void HandleHeroDefeated();

	UFUNCTION()
	void HandleEnemyDefeated();

	UFUNCTION()
	void HandleProgressRestored();

	void HeroEntered(UAshinCombatComponent* InHero);
	/** Starts the fight if the hero already stands in the zone, where no overlap event will come. */
	void EnterIfHeroInside();
	void ReleaseHero();
	UAshinProgressSubsystem* GetProgress() const;

	FAshinEncounterState Encounter;
	TWeakObjectPtr<UAshinCombatComponent> Hero;
	float RestartLeft = 0.0f;
	bool bRestartPending = false;
};
