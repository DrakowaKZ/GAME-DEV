#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "BozGurdRoute.generated.h"

class USplineComponent;

/** A place on the route where the wolf stops and points at a landmark. */
USTRUCT(BlueprintType)
struct ASHIN_API FBozGurdStop
{
	GENERATED_BODY()

	/** Where the wolf stands, relative to the route actor. Snapped to the nearest point of the spline. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boz Gurd", meta = (MakeEditWidget))
	FVector Location = FVector::ZeroVector;

	/** What the wolf looks at, relative to the route actor. The landmark itself must read without the wolf. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boz Gurd", meta = (MakeEditWidget))
	FVector LookAt = FVector::ZeroVector;

	/** Meaning of the signal. UI and audio choose the text and the sound by it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boz Gurd", meta = (Categories = "companion.signal"))
	FGameplayTag Signal;
};

/** Hand-placed path of the wolf through one scene. The spline lies on the ground, where the paws go. */
UCLASS()
class ASHIN_API ABozGurdRoute : public AActor
{
	GENERATED_BODY()

public:
	ABozGurdRoute();

	/** Stops in the order the wolf reaches them, whatever their order in the list. */
	TArray<FBozGurdStop> GetSortedStops() const;

	/** Distance along the route to the point nearest to a world location, cm. */
	float ProjectLocation(const FVector& WorldLocation) const;

	/**
	 * The same for Ashin, but continued in a straight line past both ends, so the wolf can tell
	 * that he has not reached the route yet: negative before the start, above GetLength() after the end.
	 */
	float ProjectHero(const FVector& WorldLocation) const;

	/** World position and direction at a distance along the route. */
	FTransform GetTransformAt(float Distance) const;

	float GetLength() const;

private:
	UPROPERTY(VisibleAnywhere, Category = "Boz Gurd")
	TObjectPtr<USplineComponent> Path;

	UPROPERTY(EditAnywhere, Category = "Boz Gurd")
	TArray<FBozGurdStop> Stops;
};
