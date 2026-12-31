#pragma once

#include "CoreMinimal.h"
#include "Combat/AshinCombatTuning.h"
#include "Combat/AshinCombatTypes.h"

/** What an enemy knows about the world this frame. */
struct FAshinEnemySenses
{
	bool bHeroInZone = false;
	/** The camera shows the enemy, so the player can see the preparation. */
	bool bOnScreen = false;
	/** Side of the hero along X: -1 or +1. */
	int32 HeroDirection = 1;
	bool bAssist = false;
};

/**
 * State machine of an ordinary enemy. Transitions:
 *   Idle -> Telegraph        hero in the zone and the enemy on screen
 *   Telegraph -> Idle        hero left the zone
 *   Telegraph -> Attack      preparation finished
 *   Attack -> Recovery       attack finished
 *   Recovery -> Vulnerable   pause finished
 *   Recovery -> Idle         pause finished, the attack hurt the hero and the enemy opens only after a miss
 *   Vulnerable -> Idle       open window finished
 *   Vulnerable -> Defeated   last hit
 *   Vulnerable -> Grounded   airborne enemy, sling hit that was not the last
 *   Grounded -> Idle         it takes off again
 *   Grounded -> Defeated     last hit, staff or sling
 * At most one transition per Tick, so every state is seen even on a slow frame.
 */
class ASHIN_API FAshinEnemyBrain
{
public:
	explicit FAshinEnemyBrain(const FAshinEnemyTuning& InTuning = FAshinEnemyTuning());

	/** Advances the state by game time. */
	void Tick(float DeltaSeconds, const FAshinEnemySenses& Senses);

	/** Applies one strike and reports what it did. bFromFront: the striker stands on the side the enemy faces. */
	EAshinHitResult ReceiveHit(EAshinWeapon Weapon, bool bFromFront = false);

	/** The current attack hurt the hero. A roll through it is a miss. */
	void NotifyAttackLanded() { bAttackLanded = true; }

	/** Back to waiting with full stamina: the hero was defeated or left the encounter. */
	void Reset();

	EAshinEnemyState GetState() const { return State; }
	int32 GetStamina() const { return Stamina; }

	/** Direction of the attack, fixed when the preparation starts. */
	int32 GetAttackDirection() const { return AttackDirection; }

	/** Grows with every attack, so one attack can be told from the next. */
	int32 GetAttackId() const { return AttackId; }

	/** Progress of the current state from 0 to 1. */
	float GetStateAlpha() const;

private:
	float GetStateSeconds() const;
	void EnterState(EAshinEnemyState NewState, float CarriedSeconds = 0.0f);

	FAshinEnemyTuning Tuning;
	EAshinEnemyState State = EAshinEnemyState::Idle;
	float Elapsed = 0.0f;
	/** Assist scale taken when the preparation starts, so a change of mode waits for the next attack. */
	float TelegraphScale = 1.0f;
	int32 Stamina = 0;
	int32 AttackDirection = 1;
	int32 AttackId = 0;
	bool bAttackLanded = false;
};
