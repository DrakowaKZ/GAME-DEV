#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"

/** One place where Ashin can be put back on his feet. */
struct ASHIN_API FAshinSafePoint
{
	/** Checkpoint tag, for example act1.cp1. */
	FGameplayTag Id;
	/** Position on the route: a larger number is further along. */
	int32 Order = 0;
	FTransform Transform = FTransform::Identity;
};

/**
 * Checkpoints of the loaded level and the rule for moving between them.
 * Plain C++ without a world, so automation tests cover it directly.
 */
class ASHIN_API FAshinSafePoints
{
public:
	/** Adds a point. Returns false for an invalid tag or one that is already registered. */
	bool Register(const FAshinSafePoint& Point);

	void Unregister(const FGameplayTag& Id);

	/** Returns nullptr when the point is not in the loaded level. */
	const FAshinSafePoint* Find(const FGameplayTag& Id) const;

	/**
	 * True when Candidate is further along than Current, so walking back never loses progress.
	 * A Current outside the loaded level does not block: there is nothing to compare it with.
	 */
	bool IsForward(const FGameplayTag& Current, const FGameplayTag& Candidate) const;

private:
	TArray<FAshinSafePoint> Points;
};
