#pragma once

#include "CoreMinimal.h"

/** A body in the gameplay plane: centre and half sizes along X and Z, centimetres. Depth never matters. */
struct FAshinPlaneBody
{
	float X = 0.0f;
	float Z = 0.0f;
	float HalfWidth = 0.0f;
	float HalfHeight = 0.0f;
};

namespace AshinCombat
{
	/** True if Mover touched Other anywhere on its way along X from PreviousX, so a slow frame cannot jump through. */
	ASHIN_API bool IsSweptContact(const FAshinPlaneBody& Mover, float PreviousX, const FAshinPlaneBody& Other);
}
