#pragma once

#include "CoreMinimal.h"
#include "Combat/AshinCombatTypes.h"
#include "UObject/Interface.h"
#include "AshinCombatTarget.generated.h"

UINTERFACE(BlueprintType)
class ASHIN_API UAshinCombatTarget : public UInterface
{
	GENERATED_BODY()
};

/**
 * Anything the staff or the sling can strike: enemies, the loose barrier in I.01, the practice shield in I.04.
 * Boz Gurd, the families and the contest participants must not implement it: that is what keeps them safe.
 */
class ASHIN_API IAshinCombatTarget
{
	GENERATED_BODY()

public:
	/** Applies one strike and reports what it did. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Ashin|Combat")
	EAshinHitResult ReceiveCombatHit(EAshinWeapon Weapon);
};
