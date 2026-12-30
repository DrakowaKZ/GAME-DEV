#include "Companion/BozGurdRoute.h"

#include "Components/SplineComponent.h"

ABozGurdRoute::ABozGurdRoute()
{
	PrimaryActorTick.bCanEverTick = false;
	Path = CreateDefaultSubobject<USplineComponent>(TEXT("Path"));
	SetRootComponent(Path);
}

TArray<FBozGurdStop> ABozGurdRoute::GetSortedStops() const
{
	TArray<FBozGurdStop> Sorted = Stops;
	Sorted.Sort([this](const FBozGurdStop& A, const FBozGurdStop& B)
	{
		return ProjectLocation(ActorToWorld().TransformPosition(A.Location))
			< ProjectLocation(ActorToWorld().TransformPosition(B.Location));
	});
	return Sorted;
}

float ABozGurdRoute::ProjectLocation(const FVector& WorldLocation) const
{
	return Path->GetDistanceAlongSplineAtSplineInputKey(Path->FindInputKeyClosestToWorldLocation(WorldLocation));
}

FTransform ABozGurdRoute::GetTransformAt(float Distance) const
{
	return Path->GetTransformAtDistanceAlongSpline(Distance, ESplineCoordinateSpace::World);
}

float ABozGurdRoute::GetLength() const
{
	return Path->GetSplineLength();
}
