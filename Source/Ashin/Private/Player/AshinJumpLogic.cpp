#include "Player/AshinJumpLogic.h"

void FAshinJumpLogic::Press()
{
	bHeld = true;
	bPressWaiting = true;
	PressAge = 0.f;
}

void FAshinJumpLogic::Release()
{
	bHeld = false;
}

FAshinJumpCommand FAshinJumpLogic::Tick(float DeltaTime, bool bGrounded, const FAshinMovementSettings& Settings, const FAshinJumpAssist& Assist)
{
	FAshinJumpCommand Command;

	if (bGrounded)
	{
		bCanJump = true;
		bRiseCanBeCut = false;
		AirTime = 0.f;
	}
	else
	{
		AirTime += DeltaTime;
		RiseTime += DeltaTime;
	}

	// Frame times add up with rounding errors; the tolerance keeps the last frame of a window inside it.
	if (bPressWaiting && PressAge > Assist.BufferTime + UE_KINDA_SMALL_NUMBER)
	{
		bPressWaiting = false;
	}

	if (bPressWaiting && bCanJump && AirTime <= Assist.CoyoteTime + UE_KINDA_SMALL_NUMBER)
	{
		bPressWaiting = false;
		bCanJump = false;
		bRiseCanBeCut = !Assist.bFullHeightOnTap;
		RiseTime = 0.f;
		Command.bStartJump = true;
	}
	else if (bRiseCanBeCut && !bHeld && RiseTime >= Settings.MinRiseTime - UE_KINDA_SMALL_NUMBER)
	{
		bRiseCanBeCut = false;
		Command.bCutRise = true;
	}

	PressAge += DeltaTime;
	return Command;
}

void FAshinJumpLogic::Reset()
{
	*this = FAshinJumpLogic();
}

float FAshinRunRamp::Tick(float DeltaTime, int32 Direction, bool bGrounded, const FAshinMovementSettings& Settings)
{
	const bool bTurned = Direction != 0 && Direction != HeldDirection;
	if (bTurned || (Direction == 0 && bGrounded))
	{
		HeldTime = 0.f;
		HeldDirection = Direction;
	}
	else if (Direction != 0 && bGrounded)
	{
		HeldTime = FMath::Min(HeldTime + DeltaTime, Settings.RunRampTime);
	}
	return FMath::Lerp(Settings.WalkSpeed, Settings.RunSpeed, HeldTime / Settings.RunRampTime);
}

void FAshinRunRamp::Reset()
{
	*this = FAshinRunRamp();
}
