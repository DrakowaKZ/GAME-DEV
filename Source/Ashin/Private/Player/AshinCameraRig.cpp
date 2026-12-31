#include "Player/AshinCameraRig.h"

namespace
{
	/** Eases both ends of the shift, so the view does not start or stop with a jerk. */
	float LeadOffset(float Lead, const FAshinCameraSettings& Settings)
	{
		return Settings.LeadDistance * FMath::Sin(Lead * UE_HALF_PI);
	}
}

void FAshinCameraRig::Snap(const FVector& Feet, int32 Facing, const FAshinCameraSettings& Settings)
{
	GroundZ = Feet.Z;
	LeadDirection = Facing < 0 ? -1 : 1;
	Lead = LeadDirection;
	TurnTime = 0.f;
	Center = FVector(Feet.X + LeadOffset(Lead, Settings), Feet.Y, Feet.Z + Settings.CenterHeight);
}

FVector FAshinCameraRig::Tick(float DeltaTime, const FVector& Feet, int32 Facing, bool bGrounded, const FAshinCameraSettings& Settings)
{
	TurnTime = Facing == LeadDirection ? 0.f : TurnTime + DeltaTime;
	if (TurnTime >= Settings.TurnDelay && Facing != LeadDirection)
	{
		LeadDirection = Facing;
		TurnTime = 0.f;
	}
	const float LeadStep = 2.f * DeltaTime / Settings.LeadTime;
	Lead = FMath::Clamp(Lead + LeadDirection * LeadStep, -1.f, 1.f);

	if (bGrounded || Feet.Z < GroundZ)
	{
		GroundZ = Feet.Z;
	}
	const float Follow = 1.f - FMath::Exp(-Settings.HeightFollowRate * DeltaTime);
	const float FollowedZ = FMath::Lerp(static_cast<float>(Center.Z), GroundZ + Settings.CenterHeight, Follow);
	const float FeetCenterZ = Feet.Z + Settings.CenterHeight;

	Center.X = Feet.X + LeadOffset(Lead, Settings);
	Center.Y = Feet.Y;
	Center.Z = FMath::Clamp(FollowedZ, FeetCenterZ - Settings.MaxFeetAbove, FeetCenterZ + Settings.MaxFeetBelow);
	return Center;
}

bool FAshinCameraRig::IsInView(const FVector& Point, float Margin, float AspectRatio, const FAshinCameraSettings& Settings) const
{
	const float HalfWidth = Settings.Distance * FMath::Tan(FMath::DegreesToRadians(Settings.FieldOfView * 0.5f));
	const float HalfHeight = HalfWidth / AspectRatio;
	return FMath::Abs(Point.X - Center.X) <= HalfWidth - Margin && FMath::Abs(Point.Z - Center.Z) <= HalfHeight - Margin;
}
