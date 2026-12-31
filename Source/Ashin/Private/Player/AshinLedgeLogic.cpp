#include "Player/AshinLedgeLogic.h"

namespace
{
	/** Keeps the capsule from touching the wall and the floor while it is moved without collision. */
	constexpr float LedgeSkin = 2.f;
	/** Share of the pull-up spent going up; the rest goes forward onto the platform. */
	constexpr float RiseShare = 0.65f;
}

bool FAshinLedgeLogic::CanGrab(const FAshinLedgeEdge& Edge, const FVector& Feet, float Radius, int32 Facing, float VerticalSpeed, const FAshinMovementSettings& Settings)
{
	const float Gap = (Edge.Corner.X - Feet.X) * Edge.Direction - Radius;
	const float Height = Edge.Corner.Z - Feet.Z;
	return Facing == Edge.Direction
		&& VerticalSpeed <= Settings.LedgeMaxRiseSpeed
		&& Gap >= -Radius && Gap <= Settings.LedgeReach
		&& Height >= Settings.LedgeMinHeight && Height <= Settings.LedgeMaxHeight;
}

FVector FAshinLedgeLogic::GetHangFeet(const FAshinLedgeEdge& Edge, float Radius, const FAshinMovementSettings& Settings)
{
	return FVector(Edge.Corner.X - Edge.Direction * (Radius + LedgeSkin), Edge.Corner.Y, Edge.Corner.Z - Settings.LedgeHangHeight);
}

FVector FAshinLedgeLogic::GetClimbFeet(const FAshinLedgeEdge& Edge, float Radius, float Alpha, const FAshinMovementSettings& Settings)
{
	const FVector Hang = GetHangFeet(Edge, Radius, Settings);
	const float Rise = FMath::Clamp(Alpha / RiseShare, 0.f, 1.f);
	const float Forward = FMath::Clamp((Alpha - RiseShare) / (1.f - RiseShare), 0.f, 1.f);
	const float StandX = Edge.Corner.X + Edge.Direction * (Radius + LedgeSkin);
	return FVector(Hang.X + (StandX - Hang.X) * Forward, Hang.Y, Hang.Z + (Edge.Corner.Z + LedgeSkin - Hang.Z) * Rise);
}
