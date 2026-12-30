#include "Player/AshinMovementComponent.h"

#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"
#include "Player/AshinLedge.h"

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
	RollCooldown = FMath::Max(RollCooldown - DeltaTime, 0.f);
	RegrabCooldown = FMath::Max(RegrabCooldown - DeltaTime, 0.f);

	if (bOnLedge || TryGrabLedge())
	{
		TickLedge(DeltaTime);
		MoveInput = 0.f;
		bJumpPressed = false;
		Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
		return;
	}
	bJumpPressed = false;

	const bool bRolledOffLedge = Push == EAshinPush::Roll && !IsMovingOnGround();
	if (Push != EAshinPush::None && (PushElapsed >= PushDuration || bRolledOffLedge))
	{
		EndPush();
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
	TickPush(DeltaTime);

	// A jump pressed near the end of a roll waits for it.
	const FAshinJumpCommand Jump = Push == EAshinPush::Roll ? FAshinJumpCommand() : JumpLogic.Tick(DeltaTime, bGrounded, Settings, bAssistActive ? GetData().Assist : GetData().Standard);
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
	bJumpPressed = true;
	const float Buffer = (bAssistActive ? GetData().Assist : GetData().Standard).BufferTime;
	const bool bRollEnds = Push == EAshinPush::Roll && Locks.IsEmpty() && PushDuration - PushElapsed <= Buffer;
	if (!IsMovementLocked() || bRollEnds)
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
	LeaveLedge();
	StartPush(EAshinPush::Knockback, Direction, Distance, Seconds);
	bCanWalkOffLedges = false;
}

bool UAshinMovementComponent::TryRoll()
{
	if (IsMovementLocked() || !IsMovingOnGround() || RollCooldown > 0.f)
	{
		return false;
	}
	if (!FMath::IsNearlyZero(MoveInput))
	{
		SetFacing(MoveInput > 0.f ? 1 : -1);
	}
	const FAshinMovementSettings& Settings = GetSettings();
	StartPush(EAshinPush::Roll, Facing, Settings.RollDistance, Settings.RollTime);
	RollCooldown = Settings.RollInterval;
	OnRollStarted.Broadcast();
	return true;
}

void UAshinMovementComponent::StartPush(EAshinPush Kind, int32 Direction, float Distance, float Seconds)
{
	EndPush();
	JumpLogic.Reset();
	RunRamp.Reset();
	Push = Kind;
	PushSpeed = (Direction < 0 ? -1.f : 1.f) * Distance / Seconds;
	PushDuration = Seconds;
	PushElapsed = 0.f;
}

void UAshinMovementComponent::TickPush(float DeltaTime)
{
	if (Push == EAshinPush::None)
	{
		return;
	}
	// Full input at the speed limit keeps the speed steady; without input the hero would brake.
	Velocity.X = PushSpeed;
	MaxWalkSpeed = FMath::Abs(PushSpeed);
	AddInputVector(FVector::XAxisVector * FMath::Sign(PushSpeed));
	PushElapsed += DeltaTime;
}

void UAshinMovementComponent::EndPush()
{
	if (Push == EAshinPush::None)
	{
		return;
	}
	// A roll flows into a walk, a hit stops the hero.
	Velocity.X = Push == EAshinPush::Roll ? FMath::Sign(PushSpeed) * GetSettings().WalkSpeed : 0.f;
	Push = EAshinPush::None;
	bCanWalkOffLedges = true;
}

bool UAshinMovementComponent::TryGrabLedge()
{
	if (!IsFalling() || IsMovementLocked() || RegrabCooldown > 0.f)
	{
		return false;
	}
	const FAshinMovementSettings& Settings = GetSettings();
	const FVector Feet = GetCapsuleFeet();
	TArray<AActor*> Touched;
	GetOwner()->GetOverlappingActors(Touched, AAshinLedge::StaticClass());
	for (const AActor* Actor : Touched)
	{
		FAshinLedgeEdge Edge;
		Edge.Corner = FVector(Actor->GetActorLocation().X, Feet.Y, Actor->GetActorLocation().Z);
		Edge.Direction = CastChecked<AAshinLedge>(Actor)->GetDirection();
		if (FAshinLedgeLogic::CanGrab(Edge, Feet, GetCapsuleRadius(), Facing, Velocity.Z, Settings))
		{
			Ledge = Edge;
			GrabFeet = Feet;
			LedgeTime = 0.f;
			bOnLedge = true;
			bClimbing = false;
			JumpLogic.Reset();
			RunRamp.Reset();
			StopMovementImmediately();
			// A custom mode without physics: TickLedge places the hero.
			SetMovementMode(MOVE_Custom);
			return true;
		}
	}
	return false;
}

void UAshinMovementComponent::TickLedge(float DeltaTime)
{
	const FAshinMovementSettings& Settings = GetSettings();
	const float Radius = GetCapsuleRadius();
	LedgeTime += DeltaTime;

	if (bClimbing)
	{
		const float Alpha = FMath::Min(LedgeTime / Settings.LedgeClimbTime, 1.f);
		SetFeetLocation(FAshinLedgeLogic::GetClimbFeet(Ledge, Radius, Alpha, Settings));
		if (Alpha >= 1.f)
		{
			LeaveLedge();
		}
		return;
	}

	const float Settled = FMath::Min(LedgeTime / Settings.LedgeSettleTime, 1.f);
	SetFeetLocation(FMath::Lerp(GrabFeet, FAshinLedgeLogic::GetHangFeet(Ledge, Radius, Settings), Settled));

	if (!Locks.IsEmpty())
	{
		return;
	}
	const float Towards = MoveInput * Ledge.Direction;
	if (Towards < 0.f)
	{
		LeaveLedge();
		RegrabCooldown = Settings.LedgeRegrabDelay;
	}
	else if (Settled >= 1.f && (bJumpPressed || Towards > 0.f))
	{
		bClimbing = true;
		LedgeTime = 0.f;
	}
}

void UAshinMovementComponent::LeaveLedge()
{
	if (bOnLedge)
	{
		bOnLedge = false;
		bClimbing = false;
		SetMovementMode(MOVE_Falling);
	}
}

void UAshinMovementComponent::SetFeetLocation(const FVector& Feet)
{
	const float HalfHeight = CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	GetOwner()->SetActorLocation(Feet + FVector::ZAxisVector * HalfHeight);
}

FVector UAshinMovementComponent::GetCapsuleFeet() const
{
	return GetActorLocation() - FVector::ZAxisVector * CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
}

float UAshinMovementComponent::GetCapsuleRadius() const
{
	return CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleRadius();
}

void UAshinMovementComponent::SetFacing(int32 NewFacing)
{
	Facing = NewFacing < 0 ? -1 : 1;
	GetOwner()->SetActorRotation(FRotator(0.f, Facing > 0 ? 0.f : 180.f, 0.f));
}

void UAshinMovementComponent::ResetMotion()
{
	LeaveLedge();
	EndPush();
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
