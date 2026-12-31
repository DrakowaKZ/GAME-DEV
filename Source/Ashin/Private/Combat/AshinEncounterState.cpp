#include "Combat/AshinEncounterState.h"

bool FAshinEncounterState::Enter()
{
	if (bCompleted)
	{
		return false;
	}
	bActive = true;
	const bool bFirstEntry = !bEntered;
	bEntered = true;
	return bFirstEntry;
}

void FAshinEncounterState::Leave()
{
	bActive = false;
}

bool FAshinEncounterState::Complete()
{
	if (bCompleted)
	{
		return false;
	}
	bCompleted = true;
	bActive = false;
	return true;
}

void FAshinEncounterState::Restart()
{
	bActive = false;
}

void FAshinEncounterState::RestoreCompleted(bool bInCompleted)
{
	bCompleted = bInCompleted;
	bActive = false;
	bEntered = false;
}
