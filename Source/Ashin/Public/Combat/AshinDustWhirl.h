#pragma once

#include "CoreMinimal.h"
#include "Combat/AshinEnemy.h"
#include "AshinDustWhirl.generated.h"

class UStaticMeshComponent;

/**
 * Dust Whirl, scene I.05: rises, draws a strip where the gust will go, blows, then hovers with an open centre.
 * A stone brings it down for the staff. Level geometry taller than GustHeight stops the gust and gives cover.
 */
UCLASS()
class ASHIN_API AAshinDustWhirl : public AAshinEnemy
{
	GENERATED_BODY()

public:
	AAshinDustWhirl();

protected:
	virtual void BeginPlay() override;
	virtual void StartAttack() override;
	virtual void UpdateAttack(float Alpha) override;
	virtual void UpdatePose() override;

	/** How far it rises for the attack. */
	UPROPERTY(EditDefaultsOnly, Category = "Ashin|Combat")
	float LiftHeight = 40.0f;

	/** Speed of rising and falling, cm/s. */
	UPROPERTY(EditDefaultsOnly, Category = "Ashin|Combat", meta = (ClampMin = 1))
	float LiftSpeed = 200.0f;

	/** Height of the gust above the floor. */
	UPROPERTY(EditDefaultsOnly, Category = "Ashin|Combat", meta = (ClampMin = 1))
	float GustHeight = 110.0f;

	/** Half length of the gust front along X. */
	UPROPERTY(EditDefaultsOnly, Category = "Ashin|Combat", meta = (ClampMin = 1))
	float GustHalfWidth = 20.0f;

	/** Rings move apart this many times while the centre is open. */
	UPROPERTY(EditDefaultsOnly, Category = "Ashin|Combat", meta = (ClampMin = 1))
	float OpenRingScale = 1.4f;

	/** Turning speed of the rings, degrees per second. */
	UPROPERTY(EditDefaultsOnly, Category = "Ashin|Combat")
	float SpinSpeed = 240.0f;

	/** Blockout strip on the floor along the way of the gust. */
	UPROPERTY(VisibleAnywhere, Category = "Ashin|Combat")
	TObjectPtr<UStaticMeshComponent> Strip;

	/** Blockout front of the gust. */
	UPROPERTY(VisibleAnywhere, Category = "Ashin|Combat")
	TObjectPtr<UStaticMeshComponent> Gust;

private:
	/** Way of the gust from the body to its end or to the first obstacle. */
	float MeasureGust() const;
	float GetFloorZ() const;
	void PoseRings(float Scale);

	FTransform RingsRest;
	float GustLength = 0.0f;
	float GustReach = 0.0f;
	float Lift = 0.0f;
	float SpinDegrees = 0.0f;
};
