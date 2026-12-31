#pragma once

#include "CoreMinimal.h"
#include "Combat/AshinCombatTuning.h"

/** Timing of one staff swing: windup, active phase, recovery. Knows nothing about the world. */
class ASHIN_API FAshinStaffAttack
{
public:
	explicit FAshinStaffAttack(const FAshinHeroCombatTuning& InTuning = FAshinHeroCombatTuning());

	/** Starts a swing. Returns false while the previous one is still running. */
	bool TryStart();

	/** Advances the swing by game time. */
	void Tick(float DeltaSeconds);

	/** Interrupts the swing, for example when Ashin is hit. */
	void Cancel();

	/** True from the start of the windup to the end of the recovery. */
	bool IsRunning() const { return bRunning; }

	/** True when the last Tick touched the active phase, even if a long frame stepped over it. */
	bool IsActive() const { return bActive; }

	/** Registers a target for this swing. Returns true the first time, so one swing never counts twice. */
	bool TryRegisterHit(uint32 TargetId);

private:
	FAshinHeroCombatTuning Tuning;
	TArray<uint32> HitTargets;
	float Elapsed = 0.0f;
	bool bRunning = false;
	bool bActive = false;
};
