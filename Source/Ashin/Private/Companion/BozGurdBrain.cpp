#include "Companion/BozGurdBrain.h"

void FBozGurdBrain::Reset(const FBozGurdTuning& InTuning, const TArray<float>& InStopDistances, float InRouteLength)
{
	Tuning = InTuning;
	StopDistances = InStopDistances;
	RouteLength = InRouteLength;
	NextStop = 0;
	Distance = 0.f;
	HeroIdleTime = 0.f;
	bCatchingUp = false;
	bSignalGiven = false;
	Enter(EBozGurdState::Lead);
}

void FBozGurdBrain::Advance(const FBozGurdInput& Input)
{
	const float Lead = Distance - Input.HeroDistance;
	HeroIdleTime = Input.HeroSpeed <= Tuning.HeroIdleSpeed ? HeroIdleTime + Input.DeltaSeconds : 0.f;

	// Ashin already saw what these stops point at.
	bool bPassedStop = false;
	while (StopDistances.IsValidIndex(NextStop) && Input.HeroDistance > StopDistances[NextStop])
	{
		++NextStop;
		bPassedStop = true;
		bSignalGiven = false;
	}

	switch (State)
	{
	case EBozGurdState::Lead:
	{
		if (Lead >= Tuning.LagDistance)
		{
			Enter(EBozGurdState::Wait);
			break;
		}

		bCatchingUp = Lead < (bCatchingUp ? Tuning.MinLead : 0.f);
		const bool bHeroRuns = Input.HeroSpeed > Tuning.WalkSpeed;
		Speed = bCatchingUp || bHeroRuns ? Tuning.RunSpeed : Tuning.WalkSpeed;

		const bool bHasStop = StopDistances.IsValidIndex(NextStop);
		// A skipped stop can leave the next one behind the wolf, so the distance is never lowered.
		const float Target = bHasStop ? StopDistances[NextStop] : RouteLength;
		Distance = FMath::Max(Distance, FMath::Min(Distance + Speed * Input.DeltaSeconds, Target));
		if (Distance >= Target)
		{
			Enter(bHasStop ? EBozGurdState::Point : EBozGurdState::Wait);
		}
		break;
	}

	case EBozGurdState::Point:
		SignalTime += Input.DeltaSeconds;
		if (bPassedStop)
		{
			Enter(EBozGurdState::Lead);
		}
		else if (SignalTime >= Tuning.SignalDuration)
		{
			Enter(EBozGurdState::Wait);
		}
		break;

	case EBozGurdState::Wait:
	{
		const bool bAtStop = IsAtStop();
		const bool bInRange = Lead <= Tuning.SignalRange;
		const bool bAtEnd = GetNextStop() == INDEX_NONE && Distance >= RouteLength;
		if (bAtStop && !bSignalGiven)
		{
			if (bInRange)
			{
				Enter(EBozGurdState::Point);
			}
		}
		else if (!bAtEnd && (bPassedStop || Lead <= (bAtStop ? Tuning.MinLead : Tuning.MaxLead)))
		{
			if (bAtStop)
			{
				++NextStop;
				bSignalGiven = false;
			}
			Enter(EBozGurdState::Lead);
		}
		else if (GetNextStop() != INDEX_NONE && bInRange
			&& HeroIdleTime >= (Input.bAssistMode ? Tuning.AssistRepeatDelay : Tuning.RepeatDelay))
		{
			Enter(EBozGurdState::Point);
		}
		break;
	}
	}
}

void FBozGurdBrain::Enter(EBozGurdState NewState)
{
	State = NewState;
	Speed = 0.f;
	SignalTime = 0.f;
	bSignalGiven |= NewState == EBozGurdState::Point && IsAtStop();
	if (NewState == EBozGurdState::Wait)
	{
		HeroIdleTime = 0.f;
	}
}

bool FBozGurdBrain::IsAtStop() const
{
	return StopDistances.IsValidIndex(NextStop) && Distance >= StopDistances[NextStop];
}
