#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AshinLedge.generated.h"

class UBoxComponent;

/**
 * Marks an edge the hero can grab. Place it on the top corner of the platform, with the arrow (+X of the actor)
 * pointing into the platform. Edges without this actor are never grabbed.
 */
UCLASS()
class ASHIN_API AAshinLedge : public AActor
{
	GENERATED_BODY()

public:
	AAshinLedge();

	/** 1 when the platform is towards +X, -1 towards -X. */
	UFUNCTION(BlueprintPure, Category = "Ashin|Movement")
	int32 GetDirection() const;

private:
	/** The hero looks for ledges only while touching this box. */
	UPROPERTY(VisibleAnywhere, Category = "Ashin")
	TObjectPtr<UBoxComponent> Reach;
};
