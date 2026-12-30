#pragma once

#include "CoreMinimal.h"
#include "Combat/AshinEnemy.h"
#include "AshinRubbleRunner.generated.h"

/** Rubble Runner, scene I.02: freezes, leans back, rolls low at the hero, then rests. Jump over it and strike. */
UCLASS()
class ASHIN_API AAshinRubbleRunner : public AAshinEnemy
{
	GENERATED_BODY()

public:
	AAshinRubbleRunner();

protected:
	virtual void UpdatePose() override;

	/** How far it leans back before the charge. */
	UPROPERTY(EditDefaultsOnly, Category = "Ashin|Combat")
	float LeanBackDegrees = 25.0f;

	/** Height left of the pile of rubble after the defeat. */
	UPROPERTY(EditDefaultsOnly, Category = "Ashin|Combat", meta = (ClampMin = 0.05, ClampMax = 1))
	float DefeatedHeightScale = 0.25f;
};
