#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/WorldSubsystem.h"
#include "World/AshinSafePoints.h"
#include "AshinRespawnSubsystem.generated.h"

class AActor;
class AAshinCheckpoint;
class APawn;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAshinOnRespawned, APawn*, Pawn);

/**
 * Knows the checkpoints of the loaded level and returns Ashin to them.
 * The current checkpoint itself is stored in UAshinProgressSubsystem.
 */
UCLASS()
class ASHIN_API UAshinRespawnSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	void RegisterCheckpoint(const AAshinCheckpoint& Checkpoint);
	void UnregisterCheckpoint(const AAshinCheckpoint& Checkpoint);

	/** Makes this the restore point if it is further along the route. Returns true if it changed. */
	UFUNCTION(BlueprintCallable, Category = "Ashin|World")
	bool ReachCheckpoint(FGameplayTag Id);

	/** Where to put Ashin after loading or defeat. False when no checkpoint of this level was reached. */
	UFUNCTION(BlueprintPure, Category = "Ashin|World")
	bool GetCheckpointTransform(FTransform& OutTransform) const;

	/**
	 * Returns the pawn to ReturnPoint, or to the current checkpoint, or to the player start.
	 * Progress is not touched. False if there is nowhere to go.
	 */
	UFUNCTION(BlueprintCallable, Category = "Ashin|World")
	bool Respawn(APawn* Pawn, const AActor* ReturnPoint = nullptr);

	/**
	 * Called by each checkpoint when the map starts. If it is the current one, the player continues from it
	 * instead of the start of the scene.
	 */
	void ResumeAt(const AAshinCheckpoint& Checkpoint);

	/** Fired after the pawn was moved. Combat refills health here, the camera cuts. */
	UPROPERTY(BlueprintAssignable, Category = "Ashin|World")
	FAshinOnRespawned OnRespawned;

private:
	FAshinSafePoints Points;
};
