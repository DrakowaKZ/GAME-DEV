#include "World/AshinInspectable.h"

void AAshinInspectable::ApplyState(bool bDone, bool bInstant)
{
	// The base class would hide it.
	if (bDone && !bInstant)
	{
		OnCompleted();
	}
}
