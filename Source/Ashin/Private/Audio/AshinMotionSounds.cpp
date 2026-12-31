#include "Audio/AshinMotionSounds.h"

namespace AshinMotionSounds
{
	/** Length of a step at a walk and at a run, cm, and the speeds they belong to. */
	const FVector2f StepLengths(75.f, 140.f);
	const FVector2f StepSpeeds(220.f, 520.f);

	constexpr float StandingSpeed = 10.f;
	/** Slower than this the hero stepped off an edge and did not jump. */
	constexpr float MinJumpSpeed = 100.f;
	/** A shorter time in the air is a bump in the ground. */
	constexpr float MinAirTime = 0.12f;
}

EAshinMotionSound FAshinMotionSounds::Tick(float DeltaTime, const FAshinMotion& Motion)
{
	const bool bLeftGround = bWasGrounded && !Motion.bGrounded;
	const bool bTouchedGround = !bWasGrounded && Motion.bGrounded;
	const bool bGrabbed = !bWasOnLedge && Motion.bOnLedge;
	const float TimeInAir = AirTime;
	bWasGrounded = Motion.bGrounded;
	bWasOnLedge = Motion.bOnLedge;
	AirTime = Motion.bGrounded || Motion.bOnLedge ? 0.f : AirTime + DeltaTime;

	if (bGrabbed)
	{
		return EAshinMotionSound::LedgeGrab;
	}
	if (bLeftGround && Motion.VerticalSpeed >= AshinMotionSounds::MinJumpSpeed)
	{
		return EAshinMotionSound::Jump;
	}
	if (bTouchedGround && TimeInAir >= AshinMotionSounds::MinAirTime)
	{
		return EAshinMotionSound::Land;
	}

	if (!Motion.bGrounded || Motion.bRolling || Motion.Speed < AshinMotionSounds::StandingSpeed)
	{
		StepLeft = 0.5f;
		return EAshinMotionSound::None;
	}
	StepLeft -= Motion.Speed * DeltaTime / FMath::GetMappedRangeValueClamped(AshinMotionSounds::StepSpeeds, AshinMotionSounds::StepLengths, Motion.Speed);
	if (StepLeft > 0.f)
	{
		return EAshinMotionSound::None;
	}
	StepLeft = 1.f;
	return EAshinMotionSound::Step;
}
