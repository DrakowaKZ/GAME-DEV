#pragma once

#include "CoreMinimal.h"
#include "Combat/AshinCombatTuning.h"

/** The part of a roll in which hits miss Ashin. Movement performs the roll; this only answers about damage. */
class ASHIN_API FAshinRollGuard
{
public:
	/** Roll time that means Ashin is not rolling. */
	static constexpr float NotRolling = -1.0f;

	explicit FAshinRollGuard(const FAshinHeroCombatTuning& InTuning = FAshinHeroCombatTuning());

	/** Call every frame with the seconds since the roll began. A change of mode waits until the roll is over. */
	void Update(float RollElapsed, bool bAssist);

	/** True when a hit at this moment of the roll must miss. */
	bool IsProtected(float RollElapsed) const;

private:
	FAshinHeroCombatTuning Tuning;
	bool bAssistActive = false;
};
