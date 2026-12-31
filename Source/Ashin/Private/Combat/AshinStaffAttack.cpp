#include "Combat/AshinStaffAttack.h"

FAshinStaffAttack::FAshinStaffAttack(const FAshinHeroCombatTuning& InTuning)
	: Tuning(InTuning)
{
}

bool FAshinStaffAttack::TryStart()
{
	if (bRunning)
	{
		return false;
	}
	HitTargets.Reset();
	Elapsed = 0.0f;
	bRunning = true;
	bActive = false;
	return true;
}

void FAshinStaffAttack::Tick(float DeltaSeconds)
{
	bActive = false;
	if (!bRunning)
	{
		return;
	}

	const float Previous = Elapsed;
	Elapsed += DeltaSeconds;

	const float ActiveStart = Tuning.StaffWindupSeconds;
	const float ActiveEnd = ActiveStart + Tuning.StaffActiveSeconds;
	bActive = Previous < ActiveEnd && Elapsed >= ActiveStart;
	bRunning = Elapsed < ActiveEnd + Tuning.StaffRecoverySeconds;
}

void FAshinStaffAttack::Cancel()
{
	bRunning = false;
	bActive = false;
}

bool FAshinStaffAttack::TryRegisterHit(uint32 TargetId)
{
	if (!bActive || HitTargets.Contains(TargetId))
	{
		return false;
	}
	HitTargets.Add(TargetId);
	return true;
}
