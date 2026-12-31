#pragma once

#include "CoreMinimal.h"

class UWorld;

namespace AshinCombat
{
	/** True when the player's camera shows the point. */
	ASHIN_API bool IsOnScreen(const UWorld& World, const FVector& Point);
}
