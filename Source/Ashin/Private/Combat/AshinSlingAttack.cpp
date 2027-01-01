#include "Combat/AshinSlingAttack.h"

FAshinSlingAttack::FAshinSlingAttack(const FAshinHeroCombatTuning& InTuning)
	: Tuning(InTuning)
	, Elapsed(InTuning.SlingIntervalSeconds)
{
}

bool FAshinSlingAttack::TryStart()
{
	if (Elapsed < Tuning.SlingIntervalSeconds)
	{
		return false;
	}
	Elapsed = 0.0f;
	bPreparing = true;
	return true;
}

bool FAshinSlingAttack::Tick(float DeltaSeconds)
{
	Elapsed += DeltaSeconds;
	if (!bPreparing || Elapsed < Tuning.SlingPrepSeconds)
	{
		return false;
	}
	bPreparing = false;
	return true;
}

float FAshinSlingAttack::GetReadiness() const
{
	return Tuning.SlingIntervalSeconds > 0.0f ? FMath::Min(1.0f, Elapsed / Tuning.SlingIntervalSeconds) : 1.0f;
}
