#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AshinSlingStone.generated.h"

class UAshinCombatComponent;
class UStaticMeshComponent;

/** Stone in flight. Follows its target and reports on touch; a wall or a lost target makes it a miss. */
UCLASS(NotPlaceable)
class ASHIN_API AAshinSlingStone : public AActor
{
	GENERATED_BODY()

public:
	AAshinSlingStone();

	/** InTarget may be null: the stone then flies straight along X. */
	void Launch(UAshinCombatComponent* InThrower, AActor* InTarget, int32 Facing, float InSpeed, float InRange);

	virtual void Tick(float DeltaSeconds) override;

protected:
	/** Blockout sphere until there is a model. */
	UPROPERTY(VisibleAnywhere, Category = "Ashin|Combat")
	TObjectPtr<UStaticMeshComponent> Mesh;

private:
	TWeakObjectPtr<UAshinCombatComponent> Thrower;
	TWeakObjectPtr<AActor> Target;
	FVector Direction = FVector::ForwardVector;
	float Speed = 0.0f;
	/** The stone disappears after this distance. */
	float DistanceLeft = 0.0f;
};
