#pragma once

#include "Player/AshinMovementSettings.h"

/** What the movement component must do this frame. */
struct FAshinJumpCommand
{
	bool bStartJump = false;
	/** Limit the upward speed to JumpCutSpeed. Sent once per jump at most. */
	bool bCutRise = false;
};

/**
 * Jump buffer, late jump after a ledge, and height by press length. Knows nothing about the scene.
 * Call Tick once per frame, before moving. Time stands still while the game is paused because Tick does not run.
 * Spec: section 4, "Параметры прототипа".
 */
class ASHIN_API FAshinJumpLogic
{
public:
	void Press();
	void Release();

	FAshinJumpCommand Tick(float DeltaTime, bool bGrounded, const FAshinMovementSettings& Settings, const FAshinJumpAssist& Assist);

	/** Forgets the press and the ledge, for example after a hit or a respawn. */
	void Reset();

private:
	bool bHeld = false;
	bool bPressWaiting = false;
	float PressAge = 0.f;

	/** False from the start of a jump until the next landing: one press, one jump. */
	bool bCanJump = false;
	float AirTime = 0.f;

	bool bRiseCanBeCut = false;
	float RiseTime = 0.f;
};

/** Raises the speed limit from walk to run while one direction is held on the ground. */
class ASHIN_API FAshinRunRamp
{
public:
	/** Returns the speed limit for this frame. Direction is the sign of the input, 0 for none. */
	float Tick(float DeltaTime, int32 Direction, bool bGrounded, const FAshinMovementSettings& Settings);

	void Reset();

private:
	int32 HeldDirection = 0;
	float HeldTime = 0.f;
};
