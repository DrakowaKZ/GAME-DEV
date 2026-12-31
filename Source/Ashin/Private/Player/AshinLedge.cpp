#include "Player/AshinLedge.h"

#include "Components/BoxComponent.h"

AAshinLedge::AAshinLedge()
{
	Reach = CreateDefaultSubobject<UBoxComponent>(TEXT("Reach"));
	SetRootComponent(Reach);
	// Only a search area, larger than any grab distance. The exact limits are in FAshinMovementSettings.
	Reach->SetBoxExtent(FVector(120.f, 200.f, 120.f));
	Reach->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
}

int32 AAshinLedge::GetDirection() const
{
	return GetActorForwardVector().X < 0.f ? -1 : 1;
}
