#include "World/AshinPlankSlot.h"

#include "Components/BoxComponent.h"
#include "World/AshinPlank.h"

AAshinPlankSlot::AAshinPlankSlot()
{
	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	Box->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Box->SetBoxExtent(FVector(80.f, 100.f, 90.f));
	SetRootComponent(Box);
}

bool AAshinPlankSlot::CanInteract(const APawn* Pawn) const
{
	return Pawn && Plank && Plank->CanPlaceAt(*this);
}

bool AAshinPlankSlot::Interact(APawn* Pawn)
{
	return CanInteract(Pawn) && Plank->PlaceAt(*this);
}

FVector AAshinPlankSlot::GetPlankLocation() const
{
	return GetActorTransform().TransformPosition(PlankOffset);
}
