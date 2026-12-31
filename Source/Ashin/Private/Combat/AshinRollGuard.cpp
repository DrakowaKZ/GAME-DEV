#include "Combat/AshinRollGuard.h"

FAshinRollGuard::FAshinRollGuard(const FAshinHeroCombatTuning& InTuning)
	: Tuning(InTuning)
{
}

void FAshinRollGuard::Update(float RollElapsed, bool bAssist)
{
	if (RollElapsed < 0.0f)
	{
		bAssistActive = bAssist;
	}
}

bool FAshinRollGuard::IsProtected(float RollElapsed) const
{
	const float End = bAssistActive ? Tuning.AssistRollProtectionEnd : Tuning.RollProtectionEnd;
	return RollElapsed >= Tuning.RollProtectionStart && RollElapsed < End;
}
