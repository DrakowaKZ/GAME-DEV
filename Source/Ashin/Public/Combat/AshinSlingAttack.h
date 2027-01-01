#pragma once

#include "CoreMinimal.h"
#include "Combat/AshinCombatTuning.h"

/** Timing of the sling: preparation, one release, the interval. Knows nothing about the world. */
class ASHIN_API FAshinSlingAttack
{
public:
	explicit FAshinSlingAttack(const FAshinHeroCombatTuning& InTuning = FAshinHeroCombatTuning());

	/** Starts a throw. Returns false until the interval since the previous start is over. */
	bool TryStart();

	/** Advances by game time. Returns true on the one tick that releases the stone. */
	bool Tick(float DeltaSeconds);

	/** Interrupts the preparation, for example when Ashin is hit. The interval goes on. */
	void Cancel() { bPreparing = false; }

	bool IsPreparing() const { return bPreparing; }

	/** From 0 right after a start to 1 when the next throw is ready. */
	float GetReadiness() const;

private:
	FAshinHeroCombatTuning Tuning;
	/** Seconds since the last start. */
	float Elapsed = 0.0f;
	bool bPreparing = false;
};
