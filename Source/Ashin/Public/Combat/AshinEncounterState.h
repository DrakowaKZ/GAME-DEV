#pragma once

#include "CoreMinimal.h"

/** Rules of entering, leaving and repeating one encounter. Spec: section 2, "Здоровье" and "Состояния противника". */
class ASHIN_API FAshinEncounterState
{
public:
	/** Hero entered the zone. Returns true when health must be refilled: only the first entry does that. */
	bool Enter();

	/** Hero walked out. The encounter stays unfinished. */
	void Leave();

	/** Enemy defeated. Returns true once, so the result is recorded once. */
	bool Complete();

	/** Hero was defeated or fell: the encounter waits for the next entry. A finished one stays finished. */
	void Restart();

	/** Restores a finished encounter from saved progress. */
	void RestoreCompleted(bool bInCompleted);

	bool IsActive() const { return bActive; }
	bool IsCompleted() const { return bCompleted; }

private:
	bool bActive = false;
	bool bEntered = false;
	bool bCompleted = false;
};
