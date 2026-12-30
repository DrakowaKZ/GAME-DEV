#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Player/AshinJumpLogic.h"
#include "AshinMovementComponent.generated.h"

/**
 * Moves the hero in the XZ plane with the numbers of UAshinMovementData.
 * Starts jumps itself: ACharacter::Jump and JumpZVelocity are not used.
 */
UCLASS()
class ASHIN_API UAshinMovementComponent : public UCharacterMovementComponent
{
	GENERATED_BODY()

public:
	UAshinMovementComponent();

	/** Horizontal input, -1 to 1. Counts for one frame, so input that is switched off cannot get stuck. */
	void SetMoveInput(float Axis);
	void PressJump();
	void ReleaseJump();

	/**
	 * Stops player control until the same reason is removed. Different systems can hold their own locks.
	 * The hero keeps falling or sliding to a stop.
	 */
	UFUNCTION(BlueprintCallable, Category = "Ashin|Movement")
	void AddMovementLock(FName Reason);

	UFUNCTION(BlueprintCallable, Category = "Ashin|Movement")
	void RemoveMovementLock(FName Reason);

	UFUNCTION(BlueprintPure, Category = "Ashin|Movement")
	bool IsMovementLocked() const { return KnockbackTime > 0.f || !Locks.IsEmpty(); }

	/**
	 * Pushes the hero along X at a steady speed: Distance cm in Seconds. Direction is 1 or -1.
	 * Control is locked meanwhile, facing stays, and on the ground the push stops at a ledge.
	 */
	UFUNCTION(BlueprintCallable, Category = "Ashin|Movement")
	void ApplyKnockback(int32 Direction, float Distance, float Seconds);

	/** Switches the jump windows. In the air the change waits for the landing. */
	UFUNCTION(BlueprintCallable, Category = "Ashin|Movement")
	void SetAssistMode(bool bEnabled) { bAssistRequested = bEnabled; }

	/** 1 when the hero looks along +X, -1 along -X. */
	UFUNCTION(BlueprintPure, Category = "Ashin|Movement")
	int32 GetFacing() const { return Facing; }

	/** Turns the actor at once, so its forward vector is the gameplay direction. The visible turn is on the mesh. */
	void SetFacing(int32 NewFacing);

	/** Where the capsule last stood on the ground. */
	UFUNCTION(BlueprintPure, Category = "Ashin|Movement")
	FVector GetLastGroundedLocation() const { return LastGroundedLocation; }

	/** Stops the hero and forgets pending input. Call after a teleport. */
	void ResetMotion();

	const FAshinMovementSettings& GetSettings() const;

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual float GetGravityZ() const override;

private:
	const UAshinMovementData& GetData() const;
	void TickKnockback(float DeltaTime);
	void EndKnockback();

	/** Optional. The class defaults of UAshinMovementData are used when it is empty. */
	UPROPERTY(EditDefaultsOnly, Category = "Ashin")
	TObjectPtr<UAshinMovementData> MovementData;

	FAshinJumpLogic JumpLogic;
	FAshinRunRamp RunRamp;
	TSet<FName> Locks;
	FVector LastGroundedLocation = FVector::ZeroVector;
	float MoveInput = 0.f;
	int32 Facing = 1;
	/** Signed, cm/s. */
	float KnockbackSpeed = 0.f;
	float KnockbackTime = 0.f;
	bool bAssistRequested = false;
	bool bAssistActive = false;
};
