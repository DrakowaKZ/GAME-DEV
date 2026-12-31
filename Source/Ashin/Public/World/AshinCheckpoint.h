#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "AshinCheckpoint.generated.h"

class UArrowComponent;
class UBoxComponent;

/** Saves the restore point when Ashin enters the box. The arrow shows where he reappears. */
UCLASS()
class ASHIN_API AAshinCheckpoint : public AActor
{
	GENERATED_BODY()

public:
	AAshinCheckpoint();

	FGameplayTag GetCheckpointId() const { return CheckpointId; }
	int32 GetOrder() const { return Order; }

	/** World position and facing of Ashin after a return, at capsule centre height. */
	FTransform GetSpawnTransform() const;

	virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, Category = "Ashin")
	TObjectPtr<UBoxComponent> Box;

	UPROPERTY(VisibleAnywhere, Category = "Ashin")
	TObjectPtr<UArrowComponent> SpawnPoint;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ashin", meta = (Categories = "act1,act2,act3,act4"))
	FGameplayTag CheckpointId;

	/** Position on the route, 1 for the first checkpoint of the act. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ashin", meta = (ClampMin = "1"))
	int32 Order = 1;
};
