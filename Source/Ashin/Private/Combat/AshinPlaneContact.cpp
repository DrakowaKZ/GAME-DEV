#include "Combat/AshinPlaneContact.h"

bool AshinCombat::IsSweptContact(const FAshinPlaneBody& Mover, float PreviousX, const FAshinPlaneBody& Other)
{
	const float Left = FMath::Min(PreviousX, Mover.X) - Mover.HalfWidth;
	const float Right = FMath::Max(PreviousX, Mover.X) + Mover.HalfWidth;
	const bool bAlongX = Left < Other.X + Other.HalfWidth && Right > Other.X - Other.HalfWidth;
	const bool bAlongZ = Mover.Z - Mover.HalfHeight < Other.Z + Other.HalfHeight
		&& Mover.Z + Mover.HalfHeight > Other.Z - Other.HalfHeight;
	return bAlongX && bAlongZ;
}
