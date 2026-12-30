#pragma once

#include "CoreMinimal.h"
#include "Combat/AshinCombatTarget.h"
#include "Combat/AshinCombatTuning.h"
#include "Combat/AshinEnemyBrain.h"
#include "GameFramework/Actor.h"
#include "AshinEnemy.generated.h"

class UAshinCombatComponent;
class UCapsuleComponent;
class UPoseableMeshComponent;
class USkeletalMesh;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAshinOnEnemyStateChanged, EAshinEnemyState, NewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FAshinOnEnemyDefeated);

/**
 * Ordinary enemy that prepares visibly, charges along X on a flat floor and then stays open for a while.
 * Subclasses set the numbers, the model and the poses. An arena starts and resets it; on its own it only waits.
 */
UCLASS(Abstract)
class ASHIN_API AAshinEnemy : public AActor, public IAshinCombatTarget
{
	GENERATED_BODY()

public:
	AAshinEnemy();

	virtual void Tick(float DeltaSeconds) override;
	virtual EAshinHitResult ReceiveCombatHit_Implementation(EAshinWeapon Weapon) override;

	/** The hero entered the arena. The charge never leaves MinX..MaxX. */
	void Engage(UAshinCombatComponent* InHero, float InMinX, float InMaxX);

	/** The hero left: stop where we are, wait, recover. */
	void Disengage();

	/** New attempt: return to the starting place with full stamina. */
	void ResetToStart();

	/** The encounter was finished in an earlier session: stay out of the level. */
	void RemoveAsFinished();

	/** Longer preparation, from the next attack on. */
	void SetAssistMode(bool bInAssist) { bAssist = bInAssist; }

	UFUNCTION(BlueprintPure, Category = "Ashin|Combat")
	EAshinEnemyState GetEnemyState() const { return Brain.GetState(); }

	/** For dust, sound and other signals. */
	UPROPERTY(BlueprintAssignable, Category = "Ashin|Combat")
	FAshinOnEnemyStateChanged OnStateChanged;

	UPROPERTY(BlueprintAssignable, Category = "Ashin|Combat")
	FAshinOnEnemyDefeated OnDefeated;

protected:
	virtual void BeginPlay() override;

	/** Blockout pose for the current state. Replaced by an Anim Blueprint when real animations exist. */
	virtual void UpdatePose() {}

	const FAshinEnemyBrain& GetBrain() const { return Brain; }

	/** Turns the model towards the attack and tilts it around the centre of the body. */
	void PoseAroundCentre(float Pitch);

	/** Turns the model towards the attack, tilts it around the feet and squashes it down to the floor. */
	void PoseAroundFeet(float Pitch, float HeightScale = 1.0f);

	/** Distance covered by the current charge. */
	float GetChargeTravel() const;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ashin|Combat")
	TObjectPtr<UCapsuleComponent> Body;

	/** Rotates around the centre of the body; the model hangs under it. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ashin|Combat")
	TObjectPtr<USceneComponent> Pose;

	/** Posed from code. Becomes a USkeletalMeshComponent when real animations exist. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ashin|Combat")
	TObjectPtr<UPoseableMeshComponent> Mesh;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ashin|Combat")
	FAshinEnemyTuning Tuning;

	/** Height left of the pile of stones after the defeat. */
	UPROPERTY(EditDefaultsOnly, Category = "Ashin|Combat", meta = (ClampMin = 0.05, ClampMax = 1))
	float DefeatedHeightScale = 0.25f;

	/** Imported model. Soft, because imported art is not in the repository. */
	UPROPERTY(EditDefaultsOnly, Category = "Ashin|Combat")
	TSoftObjectPtr<USkeletalMesh> MeshAsset;

private:
	bool IsOnScreen() const;
	bool IsHeroInFront() const;
	FAshinEnemySenses BuildSenses() const;
	void PlaceOnFloor();
	void MoveCharge(float Alpha);
	void AnnounceState(EAshinEnemyState PreviousState);

	FAshinEnemyBrain Brain;
	TWeakObjectPtr<UAshinCombatComponent> Hero;
	FVector StartLocation = FVector::ZeroVector;
	float MinX = 0.0f;
	float MaxX = 0.0f;
	float ChargeStartX = 0.0f;
	/** Attack that already touched the hero: one charge gives at most one contact. */
	int32 ResolvedAttackId = 0;
	bool bAssist = false;
};
