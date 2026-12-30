#include "Player/AshinMovementComponent.h"

#include "GameFramework/Actor.h"

UAshinMovementComponent::UAshinMovementComponent()
{
	bOrientRotationToMovement = false;
	SetPlaneConstraintEnabled(true);
	SetPlaneConstraintNormal(FVector::YAxisVector);

	// A flat base keeps the hero standing at the very edge instead of sliding off its rounded corner.
	bUseFlatBaseForFloorChecks = true;
	FallingLateralFriction = 0.f;
	bUseSeparateBrakingFriction = true;
	BrakingFriction = 0.f;
	BrakingDecelerationFalling = 600.f;
}

void UAshinMovementComponent::BeginPlay()
{
	Super::BeginPlay();

	const FAshinMovementSettings& Settings = GetSettings();
	MaxAcceleration = Settings.Acceleration;
	BrakingDecelerationWalking = Settings.BrakingDeceleration;
	AirControl = Settings.AirControl;
	LastGroundedLocation = GetActorLocation();
	SetFacing(FMath::Abs(GetOwner()->GetActorRotation().Yaw) > 90.f ? -1 : 1);
}

void UAshinMovementComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	if (KnockbackSpeed != 0.f && KnockbackTime <= 0.f)
	{
		EndKnockback();
	}

	const bool bGrounded = IsMovingOnGround();
	if (bGrounded)
	{
		bAssistActive = bAssistRequested;
		LastGroundedLocation = GetActorLocation();
	}

	const FAshinMovementSettings& Settings = GetSettings();
	const float Axis = IsMovementLocked() ? 0.f : MoveInput;
	MoveInput = 0.f;
	const int32 Direction = FMath::IsNearlyZero(Axis) ? 0 : (Axis > 0.f ? 1 : -1);
	if (Direction != 0)
	{
		SetFacing(Direction);
		AddInputVector(FVector::XAxisVector * Axis);
	}
	MaxWalkSpeed = RunRamp.Tick(DeltaTime, Direction, bGrounded, Settings);
	TickKnockback(DeltaTime);

	const FAshinJumpCommand Jump = JumpLogic.Tick(DeltaTime, bGrounded, Settings, bAssistActive ? GetData().Assist : GetData().Standard);
	if (Jump.bStartJump)
	{
		Velocity.Z = Settings.GetJumpSpeed();
		SetMovementMode(MOVE_Falling);
	}
	else if (Jump.bCutRise)
	{
		Velocity.Z = FMath::Min(Velocity.Z, Settings.JumpCutSpeed);
	}

	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
}

float UAshinMovementComponent::GetGravityZ() const
{
	const FAshinMovementSettings& Settings = GetSettings();
	const bool bGoingDown = IsFalling() && Velocity.Z <= 0.f;
	return -Settings.GetRiseGravity() * (bGoingDown ? Settings.FallGravityMultiplier : 1.f);
}

void UAshinMovementComponent::SetMoveInput(float Axis)
{
	MoveInput = FMath::Clamp(Axis, -1.f, 1.f);
}

void UAshinMovementComponent::PressJump()
{
	if (!IsMovementLocked())
	{
		JumpLogic.Press();
	}
}

void UAshinMovementComponent::ReleaseJump()
{
	JumpLogic.Release();
}

void UAshinMovementComponent::AddMovementLock(FName Reason)
{
	Locks.Add(Reason);
	JumpLogic.Reset();
	RunRamp.Reset();
}

void UAshinMovementComponent::RemoveMovementLock(FName Reason)
{
	Locks.Remove(Reason);
}

void UAshinMovementComponent::ApplyKnockback(int32 Direction, float Distance, float Seconds)
{
	if (Direction == 0 || Distance <= 0.f || Seconds <= 0.f)
	{
		return;
	}
	JumpLogic.Reset();
	RunRamp.Reset();
	KnockbackSpeed = (Direction < 0 ? -1.f : 1.f) * Distance / Seconds;
	KnockbackTime = Seconds;
	bCanWalkOffLedges = false;
}

void UAshinMovementComponent::TickKnockback(float DeltaTime)
{
	if (KnockbackTime <= 0.f)
	{
		return;
	}
	// Full input at the speed limit keeps the speed steady; without input the hero would brake.
	Velocity.X = KnockbackSpeed;
	MaxWalkSpeed = FMath::Abs(KnockbackSpeed);
	AddInputVector(FVector::XAxisVector * FMath::Sign(KnockbackSpeed));
	KnockbackTime -= DeltaTime;
}

void UAshinMovementComponent::EndKnockback()
{
	KnockbackTime = 0.f;
	KnockbackSpeed = 0.f;
	bCanWalkOffLedges = true;
	Velocity.X = 0.f;
}

void UAshinMovementComponent::SetFacing(int32 NewFacing)
{
	Facing = NewFacing < 0 ? -1 : 1;
	GetOwner()->SetActorRotation(FRotator(0.f, Facing > 0 ? 0.f : 180.f, 0.f));
}

void UAshinMovementComponent::ResetMotion()
{
	EndKnockback();
	StopMovementImmediately();
	ConsumeInputVector();
	JumpLogic.Reset();
	RunRamp.Reset();
	LastGroundedLocation = GetActorLocation();
}

const FAshinMovementSettings& UAshinMovementComponent::GetSettings() const
{
	return GetData().Movement;
}

const UAshinMovementData& UAshinMovementComponent::GetData() const
{
	return MovementData ? *MovementData : *GetDefault<UAshinMovementData>();
}
