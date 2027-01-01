#pragma once

#include "CoreMinimal.h"
#include "AshinCombatTypes.generated.h"

/** What Ashin strikes with. Spec: section 2, "Оружие и правила попадания". */
UENUM(BlueprintType)
enum class EAshinWeapon : uint8
{
	Staff,
	Sling
};

/** What a strike did to its target, so the feedback can tell a block from a hit. */
UENUM(BlueprintType)
enum class EAshinHitResult : uint8
{
	/** The target takes no part in combat any more. */
	Ignored,
	/** The target is protected right now: show the bounce and the shield sign. */
	Blocked,
	/** The hit counted. */
	Damaged,
	/** The hit counted and finished the target. Reported once. */
	Defeated
};

/** Behaviour states of an ordinary enemy. Spec: section 2, "Состояния противника". */
UENUM(BlueprintType)
enum class EAshinEnemyState : uint8
{
	Idle,
	Telegraph,
	Attack,
	Recovery,
	Vulnerable,
	Defeated,
	/** Brought down from the air by the sling, within reach of the staff. Dust Whirl only. */
	Grounded
};
