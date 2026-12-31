#pragma once

#include "CoreMinimal.h"
#include "Combat/AshinCombatTarget.h"
#include "World/AshinFactActor.h"
#include "AshinPracticeShield.generated.h"

/** Shield by the hearth in scene I.04. The first sling hit is recorded; it can be hit again for as long as the player likes. */
UCLASS()
class ASHIN_API AAshinPracticeShield : public AAshinFactActor, public IAshinCombatTarget
{
	GENERATED_BODY()

public:
	AAshinPracticeShield();

	virtual EAshinHitResult ReceiveCombatHit_Implementation(EAshinWeapon Weapon) override;

protected:
	virtual void ApplyState(bool bDone, bool bInstant) override;
};
