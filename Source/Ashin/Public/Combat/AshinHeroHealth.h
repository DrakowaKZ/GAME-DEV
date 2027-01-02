#pragma once

#include "CoreMinimal.h"
#include "Combat/AshinCombatTuning.h"

/** Ashin's health divisions and the short protection after a hit. Spec: section 2, "Здоровье". */
class ASHIN_API FAshinHeroHealth
{
public:
	explicit FAshinHeroHealth(const FAshinHeroCombatTuning& InTuning = FAshinHeroCombatTuning());

	/** Takes one division. Returns false while protected or already at zero. */
	bool TryDamage();

	/** Advances the protection timer by game time. */
	void Tick(float DeltaSeconds);

	/** Restores every division and clears the protection. */
	void Refill();

	int32 GetCurrent() const { return Current; }
	bool IsDepleted() const { return Current <= 0; }
	bool IsProtected() const { return ProtectionLeft > 0.0f; }

private:
	FAshinHeroCombatTuning Tuning;
	int32 Current = 0;
	float ProtectionLeft = 0.0f;
};
