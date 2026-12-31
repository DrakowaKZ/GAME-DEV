#include "World/AshinPlankState.h"

bool FAshinPlankState::Take()
{
	if (Place != EAshinPlankPlace::Stored)
	{
		return false;
	}
	Place = EAshinPlankPlace::Carried;
	return true;
}

bool FAshinPlankState::CanPlaceAt(EAshinPlankPlace Target) const
{
	const bool bIsSlot = Target == EAshinPlankPlace::Wrong || Target == EAshinPlankPlace::Correct;
	const bool bMovable = Place == EAshinPlankPlace::Carried || Place == EAshinPlankPlace::Wrong;
	return bIsSlot && bMovable && Place != Target;
}

bool FAshinPlankState::PlaceAt(EAshinPlankPlace Target)
{
	if (!CanPlaceAt(Target))
	{
		return false;
	}
	Place = Target;
	return true;
}

void FAshinPlankState::Restore(bool bSolved)
{
	Place = bSolved ? EAshinPlankPlace::Correct : EAshinPlankPlace::Stored;
}
