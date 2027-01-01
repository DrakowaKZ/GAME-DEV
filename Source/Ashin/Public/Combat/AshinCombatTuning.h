#pragma once

#include "CoreMinimal.h"
#include "AshinCombatTuning.generated.h"

/** Ashin's combat numbers. Times are seconds, distances centimetres. Defaults come from spec 1.4, section 2. */
USTRUCT(BlueprintType)
struct ASHIN_API FAshinHeroCombatTuning
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Health", meta = (ClampMin = 1))
	int32 MaxHealth = 4;

	/** Protection from further damage after a hit. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Health", meta = (ClampMin = 0))
	float HurtProtectionSeconds = 0.85f;

	/** How far a hit pushes Ashin along X. Movement performs the push. Proposed, not in the spec. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Health", meta = (ClampMin = 0))
	float KnockbackDistance = 80.0f;

	/** Duration of the push. Proposed, not in the spec. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Health", meta = (ClampMin = 0.01))
	float KnockbackSeconds = 0.2f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Staff", meta = (ClampMin = 0))
	float StaffWindupSeconds = 0.15f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Staff", meta = (ClampMin = 0.01))
	float StaffActiveSeconds = 0.10f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Staff", meta = (ClampMin = 0))
	float StaffRecoverySeconds = 0.25f;

	/** Reach in front of Ashin's centre. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Staff", meta = (ClampMin = 1))
	float StaffRange = 135.0f;

	/** Height of the strike area above the feet. Proposed, not in the spec. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Staff", meta = (ClampMin = 1))
	float StaffHeight = 180.0f;

	/** Half depth of the strike area. Keeps background scenery out of reach. Proposed, not in the spec. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Staff", meta = (ClampMin = 1))
	float StaffHalfDepth = 60.0f;

	/** A hit misses Ashin from this moment of a roll. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Roll", meta = (ClampMin = 0))
	float RollProtectionStart = 0.07f;

	/** End of the protection; this moment itself is not protected. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Roll", meta = (ClampMin = 0))
	float RollProtectionEnd = 0.24f;

	/** End of the protection in assist mode. Spec gives the length, 0.25 s; keeping the start is proposed. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Roll", meta = (ClampMin = 0))
	float AssistRollProtectionEnd = 0.32f;

	/** Swing before the stone flies. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sling", meta = (ClampMin = 0))
	float SlingPrepSeconds = 0.35f;

	/** From the start of one throw to the start of the next. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sling", meta = (ClampMin = 0))
	float SlingIntervalSeconds = 0.90f;

	/** Straight distance from Ashin's centre to the target's. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sling", meta = (ClampMin = 1))
	float SlingRange = 600.0f;

	/** Speed of the stone: 6 m in 0.3 s. Proposed, not in the spec. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sling", meta = (ClampMin = 1))
	float SlingStoneSpeed = 2000.0f;
};

/** Numbers of one ordinary enemy. Defaults are the Rubble Runner's. */
USTRUCT(BlueprintType)
struct ASHIN_API FAshinEnemyTuning
{
	GENERATED_BODY()

	/** Visible preparation before the attack. Spec: 0.8 s for the Rubble Runner. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Timing", meta = (ClampMin = 0.01))
	float TelegraphSeconds = 0.8f;

	/** Duration of the charge. Proposed, not in the spec. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Timing", meta = (ClampMin = 0.01))
	float AttackSeconds = 0.8f;

	/** Pause between the end of the attack and the open window. The Rubble Runner opens as soon as it stops. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Timing", meta = (ClampMin = 0))
	float RecoverySeconds = 0.0f;

	/** How long the enemy can be hurt after an attack. Spec: 1.5 s for the Rubble Runner. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Timing", meta = (ClampMin = 0.01))
	float OpenSeconds = 1.5f;

	/** Preparation is this many times longer in assist mode. Spec: 1.5. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Timing", meta = (ClampMin = 1))
	float AssistTelegraphScale = 1.5f;

	/** Hits needed to defeat the enemy. Spec: 2 for the Rubble Runner. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Health", meta = (ClampMin = 1))
	int32 Stamina = 2;

	/** Length of the charge. Proposed, not in the spec. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement", meta = (ClampMin = 0))
	float AttackDistance = 400.0f;

	/** Hits from the side the enemy faces bounce off even while it is open. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Defence")
	bool bFrontGuarded = false;

	/** An attack that hurt the hero gives no open window. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Defence")
	bool bOpensOnlyAfterMiss = false;

	/** Flint Sentinel, spec section 2. Length and time of the lunge are proposed. */
	static FAshinEnemyTuning FlintSentinel();

	/** Flies: only the sling reaches it in the open window, and the hit brings it down to the staff. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Defence")
	bool bAirborne = false;

	/** How long an airborne enemy stays down. Spec: 1.6 s for the Dust Whirl. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Timing", meta = (ClampMin = 0.01))
	float GroundedSeconds = 1.6f;

	/** Dust Whirl, spec section 2. Length and time of the gust are proposed. */
	static FAshinEnemyTuning DustWhirl();
};
