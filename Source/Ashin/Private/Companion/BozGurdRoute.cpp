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

float ABozGurdRoute::ProjectHero(const FVector& WorldLocation) const
{
	const float Distance = ProjectLocation(WorldLocation);
	const float Length = GetLength();
	const bool bAtStart = Distance <= KINDA_SMALL_NUMBER;
	if (!bAtStart && Distance < Length - KINDA_SMALL_NUMBER)
	{
		return Distance;
	}

	const FTransform End = GetTransformAt(bAtStart ? 0.f : Length);
	const float Beyond = FVector::DotProduct(WorldLocation - End.GetLocation(), End.GetUnitAxis(EAxis::X).GetSafeNormal2D());
	return bAtStart ? FMath::Min(Beyond, 0.f) : Length + FMath::Max(Beyond, 0.f);
}

float ABozGurdRoute::GetLength() const
{
	return Path->GetSplineLength();
}
