#include "World/AshinPickup.h"

#include "Components/StaticMeshComponent.h"

AAshinPickup::AAshinPickup()
{
	// Lies on the path and must not stop Ashin.
	Mesh->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
}

bool AAshinPickup::CanInteract(const APawn* Pawn) const
{
	return Pawn && !IsDone();
}

bool AAshinPickup::Interact(APawn* Pawn)
{
	return CanInteract(Pawn) && Complete();
}
