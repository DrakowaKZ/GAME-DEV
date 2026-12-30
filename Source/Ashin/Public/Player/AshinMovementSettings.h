#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "AshinMovementSettings.generated.h"

/** Forgiveness of the jump input. Assist mode uses a second, wider set. */
USTRUCT(BlueprintType)
struct ASHIN_API FAshinJumpAssist
{
	GENERATED_BODY()

	/** A press this many seconds before landing still jumps. Spec: 0.12. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Jump", meta = (ClampMin = "0", Units = "s"))
	float BufferTime = 0.12f;

	/** A press this many seconds after leaving a ledge still jumps. Spec: 0.10. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Jump", meta = (ClampMin = "0", Units = "s"))
	float CoyoteTime = 0.10f;

	/** A short press gives the full height. Spec: on in assist mode. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Jump")
	bool bFullHeightOnTap = false;
};

/** Walk, run and jump numbers of the hero. Lengths in cm, times in seconds. */
USTRUCT(BlueprintType)
struct ASHIN_API FAshinMovementSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Run", meta = (ClampMin = "1"))
	float WalkSpeed = 220.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Run", meta = (ClampMin = "1"))
	float RunSpeed = 520.f;

	/** Holding a direction this long takes the hero from WalkSpeed to RunSpeed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Run", meta = (ClampMin = "0.01"))
	float RunRampTime = 0.5f;

	/** 2200 reaches walking speed in 0.1 s. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Run", meta = (ClampMin = "1"))
	float Acceleration = 2200.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Run", meta = (ClampMin = "1"))
	float BrakingDeceleration = 2600.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Run", meta = (ClampMin = "0", ClampMax = "1"))
	float AirControl = 0.6f;

	/** Degrees per second of the visible turn of the mesh. The actor itself turns at once. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Run", meta = (ClampMin = "1"))
	float TurnRate = 1080.f;

	/** Height with the button held. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Jump", meta = (ClampMin = "1"))
	float JumpHeight = 180.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Jump", meta = (ClampMin = "0.05"))
	float TimeToApex = 0.42f;

	/** Gravity on the way down relative to the way up. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Jump", meta = (ClampMin = "1"))
	float FallGravityMultiplier = 1.6f;

	/** Upward speed left after the button is released early. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Jump", meta = (ClampMin = "0"))
	float JumpCutSpeed = 450.f;

	/** The rise is never cut sooner, so the shortest tap still clears a low step. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Jump", meta = (ClampMin = "0"))
	float MinRiseTime = 0.05f;

	/** Spec: 0.33. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Roll", meta = (ClampMin = "0.01"))
	float RollTime = 0.33f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Roll", meta = (ClampMin = "1"))
	float RollDistance = 260.f;

	/** From the start of one roll to the start of the next. Spec: 0.65. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Roll", meta = (ClampMin = "0"))
	float RollInterval = 0.65f;

	/** Largest gap between the hero and the edge. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ledge", meta = (ClampMin = "0"))
	float LedgeReach = 40.f;

	/** The edge must be this far above the feet, up to LedgeMaxHeight. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ledge", meta = (ClampMin = "0"))
	float LedgeMinHeight = 90.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ledge", meta = (ClampMin = "0"))
	float LedgeMaxHeight = 200.f;

	/** Height of the edge above the feet while hanging. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ledge", meta = (ClampMin = "0"))
	float LedgeHangHeight = 170.f;

	/** A faster rise passes the edge, so a jump is not cut short by it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ledge", meta = (ClampMin = "0"))
	float LedgeMaxRiseSpeed = 150.f;

	/** Time to reach the hanging position. The pull-up starts no sooner. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ledge", meta = (ClampMin = "0.01"))
	float LedgeSettleTime = 0.1f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ledge", meta = (ClampMin = "0.01"))
	float LedgeClimbTime = 0.45f;

	/** After letting go no edge is grabbed for this long. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ledge", meta = (ClampMin = "0"))
	float LedgeRegrabDelay = 0.25f;

	/** v = 2H / T */
	float GetJumpSpeed() const { return 2.f * JumpHeight / TimeToApex; }

	/** g = 2H / T^2, as a positive number. */
	float GetRiseGravity() const { return 2.f * JumpHeight / FMath::Square(TimeToApex); }
};

/** Movement numbers as an asset (DA_AshinMovement). Without one the values above are used. */
UCLASS(BlueprintType)
class ASHIN_API UAshinMovementData : public UDataAsset
{
	GENERATED_BODY()

public:
	UAshinMovementData();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement", meta = (ShowOnlyInnerProperties))
	FAshinMovementSettings Movement;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement")
	FAshinJumpAssist Standard;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement")
	FAshinJumpAssist Assist;
};
