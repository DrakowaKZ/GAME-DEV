#pragma once

#include "Player/AshinMovementSettings.h"

/** An edge in the XZ plane. Direction points from the air into the platform, 1 or -1 along X. */
struct FAshinLedgeEdge
{
	FVector Corner = FVector::ZeroVector;
	int32 Direction = 1;
};

/** Geometry of grabbing, hanging and pulling up. Works on the hero's feet and knows nothing about the scene. */
struct ASHIN_API FAshinLedgeLogic
{
	/** True when a hero in the air can take hold of the edge. VerticalSpeed is positive on the way up. */
	static bool CanGrab(const FAshinLedgeEdge& Edge, const FVector& Feet, float Radius, int32 Facing, float VerticalSpeed, const FAshinMovementSettings& Settings);

	/** Where the feet are while hanging. */
	static FVector GetHangFeet(const FAshinLedgeEdge& Edge, float Radius, const FAshinMovementSettings& Settings);

	/** Feet during the pull-up. Alpha goes from 0, hanging, to 1, standing on the platform. */
	static FVector GetClimbFeet(const FAshinLedgeEdge& Edge, float Radius, float Alpha, const FAshinMovementSettings& Settings);
};
