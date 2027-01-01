#pragma once

#include "CoreMinimal.h"

/** Something the sling could aim at, in the gameplay plane. */
struct FAshinSlingCandidate
{
	float X = 0.0f;
	float Z = 0.0f;
	/** On screen and not behind a wall. */
	bool bVisible = false;
};

namespace AshinCombat
{
	/**
	 * Index of the nearest visible candidate in front of the hero and within Range, or INDEX_NONE.
	 * Equal distances go to the earlier one, so pass the candidates ordered by identifier.
	 */
	ASHIN_API int32 PickSlingTarget(const TArray<FAshinSlingCandidate>& Candidates, float HeroX, float HeroZ, int32 Facing, float Range);
}
