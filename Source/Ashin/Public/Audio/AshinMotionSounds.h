#pragma once

#include "CoreMinimal.h"

/** How the hero moves in this frame. */
struct ASHIN_API FAshinMotion
{
	bool bGrounded = true;
	bool bRolling = false;
	bool bOnLedge = false;
	/** Horizontal, cm/s, never negative. */
	float Speed = 0.f;
	/** Up is positive, cm/s. */
	float VerticalSpeed = 0.f;
};

enum class EAshinMotionSound : uint8
{
	None,
	Step,
	Jump,
	Land,
	LedgeGrab,
};

/** Decides from the hero's movement which sound is due. Plain C++ without a world, so tests cover it directly. */
class ASHIN_API FAshinMotionSounds
{
public:
	EAshinMotionSound Tick(float DeltaTime, const FAshinMotion& Motion);

private:
	/** Way to go until the next step, as a part of a step. A walk starts with half a step. */
	float StepLeft = 0.5f;
	float AirTime = 0.f;
	bool bWasGrounded = true;
	bool bWasOnLedge = false;
};
