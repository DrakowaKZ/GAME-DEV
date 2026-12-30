#pragma once

#include "CoreMinimal.h"
#include "Combat/AshinEnemy.h"
#include "AshinFlintSentinel.generated.h"

/**
 * Flint Sentinel, scene I.03: turns its plate edge-on, pushes it forward as the signal and lunges.
 * Roll through the lunge, then strike from behind: the plate always covers the front.
 */
UCLASS()
class ASHIN_API AAshinFlintSentinel : public AAshinEnemy
{
	GENERATED_BODY()

public:
	AAshinFlintSentinel();

protected:
	virtual void BeginPlay() override;
	virtual void UpdatePose() override;

	/**
	 * Part of the preparation at which the plate goes forward: the signal to roll.
	 * 0.55 leaves 0.4 s before the lunge. From 2 m away a roll must start within 0.43 s of the signal; a later signal
	 * would ask for faster reactions than a child has.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Ashin|Combat", meta = (ClampMin = 0.05, ClampMax = 0.95))
	float SignalAlpha = 0.55f;

	/** Part of the preparation the plate needs to go forward. */
	UPROPERTY(EditDefaultsOnly, Category = "Ashin|Combat", meta = (ClampMin = 0.01))
	float SignalRampAlpha = 0.15f;

	/** How far the plate goes forward, centimetres. */
	UPROPERTY(EditDefaultsOnly, Category = "Ashin|Combat")
	float PlateReach = 20.0f;

	/** Forward lean during the lunge. */
	UPROPERTY(EditDefaultsOnly, Category = "Ashin|Combat")
	float LungeLeanDegrees = 12.0f;

	/** Forward slump while it is open. */
	UPROPERTY(EditDefaultsOnly, Category = "Ashin|Combat")
	float OpenLeanDegrees = 20.0f;

private:
	/** Turned: 0 covers the front, 1 is edge-on. Forward: 0 to 1 of PlateReach. */
	void PosePlate(float Turned, float Forward);

	/** Plate in the imported pose, in the space of the mesh component. */
	FTransform PlateRest;
};
