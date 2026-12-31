#include "World/AshinSafePoints.h"

bool FAshinSafePoints::Register(const FAshinSafePoint& Point)
{
	if (!Point.Id.IsValid() || Find(Point.Id))
	{
		return false;
	}
	Points.Add(Point);
	return true;
}

void FAshinSafePoints::Unregister(const FGameplayTag& Id)
{
	Points.RemoveAll([&Id](const FAshinSafePoint& Point) { return Point.Id == Id; });
}

const FAshinSafePoint* FAshinSafePoints::Find(const FGameplayTag& Id) const
{
	return Points.FindByPredicate([&Id](const FAshinSafePoint& Point) { return Point.Id == Id; });
}

bool FAshinSafePoints::IsForward(const FGameplayTag& Current, const FGameplayTag& Candidate) const
{
	const FAshinSafePoint* To = Find(Candidate);
	if (!To)
	{
		return false;
	}
	const FAshinSafePoint* From = Find(Current);
	return !From || To->Order > From->Order;
}
