#pragma once

#include "CoreMinimal.h"
#include "BozGurdBrain.generated.h"

/** What Boz Gurd is doing. Spec: section 2, "Механики, состояния и защита от блокировок". */
UENUM(BlueprintType)
enum class EBozGurdState : uint8
{
	/** Walks or runs ahead along the route. */
	Lead,
	/** Stands and looks at the landmark of the next stop. */
	Point,
	/** Stands until Ashin comes closer. */
	Wait,
};

/** Tuning values. None of them come from the spec: they are starting points for the movement test. */
USTRUCT(BlueprintType)
struct ASHIN_API FBozGurdTuning
{
	GENERATED_BODY()

	/** At a stop, Ashin has to come this close before the wolf moves on, cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Distance", meta = (ClampMin = "0"))
	float MinLead = 250.f;

	/** After stopping for a lagging Ashin, the wolf moves on at this distance, cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Distance", meta = (ClampMin = "0"))
	float MaxLead = 400.f;

	/** The wolf stops when Ashin is this far behind, cm. Keep it above MaxLead. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Distance", meta = (ClampMin = "0"))
	float LagDistance = 500.f;

	/** Walking speed, cm/s. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Speed", meta = (ClampMin = "0"))
	float WalkSpeed = 240.f;

	/** Running speed, cm/s. Keep it above Ashin's run, or an overtaken wolf never catches up. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Speed", meta = (ClampMin = "0"))
	float RunSpeed = 570.f;

	/** Ashin counts as standing still at or below this speed, cm/s. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Speed", meta = (ClampMin = "0"))
	float HeroIdleSpeed = 10.f;

	/** Ashin has to be this close to be given a signal, cm. The camera shows about 890 cm ahead of him. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Signal", meta = (ClampMin = "0"))
	float SignalRange = 800.f;

	/** How long one signal lasts, s. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Signal", meta = (ClampMin = "0"))
	float SignalDuration = 1.5f;

	/** The signal repeats after Ashin stands still for this long, s. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Signal", meta = (ClampMin = "0"))
	float RepeatDelay = 6.f;

	/** The same delay in assist mode, s. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Signal", meta = (ClampMin = "0"))
	float AssistRepeatDelay = 3.f;
};

/** What the wolf knows about Ashin this frame. */
struct FBozGurdInput
{
	/** Ashin's position projected onto the route, cm from its start. Negative before the route begins. */
	float HeroDistance = 0.f;
	float HeroSpeed = 0.f;
	bool bAssistMode = false;
	float DeltaSeconds = 0.f;
};

/**
 * Decides what the wolf does and how far along the route it is. Works only with distances,
 * so it is tested without a level. Nothing in a scene may wait for it: the wolf hints, Ashin acts.
 *
 * | From  | To    | When                                                              |
 * |-------|-------|-------------------------------------------------------------------|
 * | Lead  | Point | reached the next stop                                             |
 * | Lead  | Wait  | Ashin lags by LagDistance, or the route ended                     |
 * | Point | Wait  | SignalDuration passed                                             |
 * | Point | Lead  | Ashin went past the stop                                          |
 * | Wait  | Point | at a stop with an unseen signal, and Ashin came within SignalRange |
 * | Wait  | Lead  | Ashin came close enough or went past the stop                     |
 * | Wait  | Point | Ashin stood still within SignalRange for the repeat delay         |
 */
class ASHIN_API FBozGurdBrain
{
public:
	/** Starts a route from its beginning. StopDistances must be ascending and within the route. */
	void Reset(const FBozGurdTuning& InTuning, const TArray<float>& InStopDistances, float InRouteLength);

	/** Advances one frame. Makes at most one state change, so the caller can compare states to detect it. */
	void Advance(const FBozGurdInput& Input);

	EBozGurdState GetState() const { return State; }

	/** Position along the route, cm. Never decreases and never leaves the route. */
	float GetDistance() const { return Distance; }

	/** Current speed, cm/s. Zero unless leading. */
	float GetSpeed() const { return Speed; }

	/** Index of the stop the wolf leads to or points at, INDEX_NONE after the last one. */
	int32 GetNextStop() const { return StopDistances.IsValidIndex(NextStop) ? NextStop : INDEX_NONE; }

private:
	void Enter(EBozGurdState NewState);
	bool IsAtStop() const;

	FBozGurdTuning Tuning;
	TArray<float> StopDistances;
	float RouteLength = 0.f;

	EBozGurdState State = EBozGurdState::Wait;
	int32 NextStop = 0;
	float Distance = 0.f;
	float Speed = 0.f;
	float SignalTime = 0.f;
	float HeroIdleTime = 0.f;
	bool bCatchingUp = false;

	/** The signal of NextStop was given at least once. */
	bool bSignalGiven = false;
};
