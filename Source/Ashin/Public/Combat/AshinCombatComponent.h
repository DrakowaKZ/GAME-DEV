#pragma once

#include "CoreMinimal.h"
#include "Combat/AshinCombatTuning.h"
#include "Combat/AshinCombatTypes.h"
#include "Combat/AshinHeroHealth.h"
#include "Combat/AshinRollGuard.h"
#include "Combat/AshinSlingAttack.h"
#include "Combat/AshinStaffAttack.h"
#include "Components/ActorComponent.h"
#include "AshinCombatComponent.generated.h"

/** Seconds since the current roll began, or a negative number when Ashin is not rolling. */
DECLARE_DELEGATE_RetVal(float, FAshinRollElapsedSource);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FAshinOnHealthChanged, int32, Current, int32, Max);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAshinOnInCombatChanged, bool, bInCombat);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FAshinOnStaffStarted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FAshinOnSlingStarted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FAshinOnSlingReleased);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAshinOnSlingTargetChanged, AActor*, Target);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FAshinOnStrikeLanded, EAshinHitResult, Result, FVector, Location);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAshinOnHurt, int32, KnockbackDirection);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FAshinOnHeroDefeated);

/**
 * Ashin's side of combat: health, the staff and the sling. Add it to the hero; the input handler calls TryStaffAttack
 * and TrySlingAttack.
 * Movement, UI, animation and sound listen to the events and are not referenced from here.
 * The hero binds RollElapsedSource, so combat knows when a roll protects.
 * Time runs on the component tick, so a game pause stops every combat timer.
 */
UCLASS(ClassGroup = (Ashin), meta = (BlueprintSpawnableComponent))
class ASHIN_API UAshinCombatComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UAshinCombatComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Starts a staff swing, on the ground or in the air. Returns false when it cannot start now, also during a roll. */
	UFUNCTION(BlueprintCallable, Category = "Ashin|Combat")
	bool TryStaffAttack();

	/** Starts a sling throw at the outlined target, or straight ahead without one. Returns false when it cannot start now. */
	UFUNCTION(BlueprintCallable, Category = "Ashin|Combat")
	bool TrySlingAttack();

	/** Called by the stone when it reaches its target. */
	void ResolveStone(AActor* Target, const FVector& Location);

	/** What the sling aims at, for the outline. Null without a sling or a target. */
	UFUNCTION(BlueprintPure, Category = "Ashin|Combat")
	AActor* GetSlingTarget() const;

	/** From 0 right after a throw starts to 1 when the next one is ready. */
	UFUNCTION(BlueprintPure, Category = "Ashin|Combat")
	float GetSlingReadiness() const { return Sling.GetReadiness(); }

	/** An adult gave Ashin the sling in I.04, or the test override is on. */
	UFUNCTION(BlueprintPure, Category = "Ashin|Combat")
	bool HasSling() const;

	/** Takes one hit from an attack that came from SourceX. Returns false while Ashin is protected, by an earlier hit or by a roll. */
	UFUNCTION(BlueprintCallable, Category = "Ashin|Combat")
	bool ReceiveAttack(float SourceX);

	/** Restores all health and allows acting again. */
	UFUNCTION(BlueprintCallable, Category = "Ashin|Combat")
	void RefillHealth();

	/** True during a staff swing or while the sling is being swung. The hero must not start a roll then. */
	UFUNCTION(BlueprintPure, Category = "Ashin|Combat")
	bool IsAttacking() const { return Staff.IsRunning() || Sling.IsPreparing(); }

	/** Longer roll protection, from the next roll on. Arenas have their own switch for the enemies. */
	UFUNCTION(BlueprintCallable, Category = "Ashin|Combat")
	void SetAssistMode(bool bInAssist) { bAssist = bInAssist; }

	/** Bound by the hero to the movement. Unbound means Ashin never rolls. */
	FAshinRollElapsedSource RollElapsedSource;

	/** Numbers in use, for the movement and the animation that follow the combat events. */
	const FAshinHeroCombatTuning& GetTuning() const { return Tuning; }

	/** Told by the arena; the HUD shows health only while this is true. */
	void SetInCombat(bool bNewInCombat);

	UFUNCTION(BlueprintPure, Category = "Ashin|Combat")
	int32 GetHealth() const { return Health.GetCurrent(); }

	UFUNCTION(BlueprintPure, Category = "Ashin|Combat")
	int32 GetMaxHealth() const { return Tuning.MaxHealth; }

	UFUNCTION(BlueprintPure, Category = "Ashin|Combat")
	bool IsInCombat() const { return bInCombat; }

	/** Ashin picked the staff up in I.01, or the test override is on. */
	UFUNCTION(BlueprintPure, Category = "Ashin|Combat")
	bool HasStaff() const;

	UPROPERTY(BlueprintAssignable, Category = "Ashin|Combat")
	FAshinOnHealthChanged OnHealthChanged;

	UPROPERTY(BlueprintAssignable, Category = "Ashin|Combat")
	FAshinOnInCombatChanged OnInCombatChanged;

	UPROPERTY(BlueprintAssignable, Category = "Ashin|Combat")
	FAshinOnStaffStarted OnStaffStarted;

	UPROPERTY(BlueprintAssignable, Category = "Ashin|Combat")
	FAshinOnSlingStarted OnSlingStarted;

	/** The stone left the sling. */
	UPROPERTY(BlueprintAssignable, Category = "Ashin|Combat")
	FAshinOnSlingReleased OnSlingReleased;

	/** For the target outline. Target is null when there is nothing to aim at. */
	UPROPERTY(BlueprintAssignable, Category = "Ashin|Combat")
	FAshinOnSlingTargetChanged OnSlingTargetChanged;

	/** A strike reached a target: blocked, damaged or defeated it. */
	UPROPERTY(BlueprintAssignable, Category = "Ashin|Combat")
	FAshinOnStrikeLanded OnStrikeLanded;

	/** Ashin was hit. Direction along X in which to push him: -1 or +1. */
	UPROPERTY(BlueprintAssignable, Category = "Ashin|Combat")
	FAshinOnHurt OnHurt;

	/** The last health division was taken. The arena brings Ashin back to its safe point. */
	UPROPERTY(BlueprintAssignable, Category = "Ashin|Combat")
	FAshinOnHeroDefeated OnDefeated;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ashin|Combat")
	FAshinHeroCombatTuning Tuning;

	/** For test maps only: allows the staff before it is found. */
	UPROPERTY(EditAnywhere, Category = "Ashin|Combat")
	bool bStaffWithoutPickup = false;

	/** For test maps only: allows the sling before it is given. */
	UPROPERTY(EditAnywhere, Category = "Ashin|Combat")
	bool bSlingWithoutPickup = false;

private:
	float GetRollElapsed() const;
	void StrikeWithStaff();
	bool HasFact(FName Fact) const;
	int32 GetFacing() const;
	bool CanSlingSee(const AActor& Target) const;
	AActor* FindSlingTarget() const;
	void UpdateSlingTarget();
	void ReleaseStone();
	void ReportStrike(AActor& Target, EAshinWeapon Weapon, const FVector& Location);
	void BroadcastHealth();

	FAshinHeroHealth Health;
	FAshinStaffAttack Staff;
	FAshinRollGuard RollGuard;
	FAshinSlingAttack Sling;
	/** Kept from the start of a throw to its release. */
	TWeakObjectPtr<AActor> SlingTarget;
	bool bInCombat = false;
	bool bAssist = false;
};
