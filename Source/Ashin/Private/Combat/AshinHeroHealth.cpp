#include "Combat/AshinHeroHealth.h"

FAshinHeroHealth::FAshinHeroHealth(const FAshinHeroCombatTuning& InTuning)
	: Tuning(InTuning)
	, Current(InTuning.MaxHealth)
{
}

bool FAshinHeroHealth::TryDamage()
{
	if (IsDepleted() || IsProtected())
	{
		return false;
	}
	--Current;
	ProtectionLeft = Tuning.HurtProtectionSeconds;
	return true;
}

void FAshinHeroHealth::Tick(float DeltaSeconds)
{
	ProtectionLeft = FMath::Max(0.0f, ProtectionLeft - DeltaSeconds);
}

void FAshinHeroHealth::Refill()
{
	Current = Tuning.MaxHealth;
	ProtectionLeft = 0.0f;
}
