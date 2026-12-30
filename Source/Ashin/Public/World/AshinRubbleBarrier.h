#pragma once

#include "CoreMinimal.h"
#include "Combat/AshinCombatTarget.h"
#include "World/AshinFactActor.h"
#include "AshinRubbleBarrier.generated.h"

/** Loose rubble that blocks the path until the staff hits it. */
UCLASS()
class ASHIN_API AAshinRubbleBarrier : public AAshinFactActor, public IAshinCombatTarget
{
	GENERATED_BODY()

public:
	/** Only the staff clears the rubble; the sling is ignored. */
	virtual EAshinHitResult ReceiveCombatHit_Implementation(EAshinWeapon Weapon) override;

	/** Records the barrier as cleared. Returns true if this hit cleared the path. */
	UFUNCTION(BlueprintCallable, Category = "Ashin|World")
	bool HitByStaff();
};
