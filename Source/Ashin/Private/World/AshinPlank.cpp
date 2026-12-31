#include "World/AshinPlank.h"

#include "AshinLog.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "World/AshinPlankSlot.h"

AAshinPlank::AAshinPlank()
{
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));

	Reach = CreateDefaultSubobject<UBoxComponent>(TEXT("Reach"));
	Reach->SetupAttachment(Mesh);
	// The blockout scales the mesh to the size of the section; the reach must not grow with it.
	Reach->SetUsingAbsoluteScale(true);
	Reach->SetBoxExtent(FVector(200.f, 200.f, 120.f));
	Reach->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
}

void AAshinPlank::BeginPlay()
{
	// Before the base class, which applies the saved state.
	HomeLocation = GetActorLocation();
	if (!CorrectSlot)
	{
		UE_LOG(LogAshin, Error, TEXT("%s has no CorrectSlot: the crossing cannot be solved"), *GetName());
	}
	Super::BeginPlay();
}

bool AAshinPlank::CanInteract(const APawn* Pawn) const
{
	return Pawn && State.GetPlace() == EAshinPlankPlace::Stored;
}

bool AAshinPlank::Interact(APawn* Pawn)
{
	if (!Pawn || !State.Take())
	{
		return false;
	}
	SetActorHiddenInGame(true);
	SetActorEnableCollision(false);
	return true;
}

bool AAshinPlank::CanPlaceAt(const AAshinPlankSlot& Slot) const
{
	return State.CanPlaceAt(PlaceOf(Slot));
}

bool AAshinPlank::PlaceAt(const AAshinPlankSlot& Slot)
{
	const EAshinPlankPlace Target = PlaceOf(Slot);
	if (!State.PlaceAt(Target))
	{
		return false;
	}
	ShowAt(Slot.GetPlankLocation());
	const bool bCorrect = Target == EAshinPlankPlace::Correct;
	if (bCorrect)
	{
		Complete();
	}
	OnPlaced.Broadcast(bCorrect);
	return true;
}

void AAshinPlank::ApplyState(bool bDone, bool bInstant)
{
	// The base class would hide the section: here "done" means that it stands at the shoal.
	State.Restore(bDone);
	ShowAt(bDone && CorrectSlot ? CorrectSlot->GetPlankLocation() : HomeLocation);
	if (bDone && !bInstant)
	{
		OnCompleted();
	}
}

EAshinPlankPlace AAshinPlank::PlaceOf(const AAshinPlankSlot& Slot) const
{
	return &Slot == CorrectSlot.Get() ? EAshinPlankPlace::Correct : EAshinPlankPlace::Wrong;
}

void AAshinPlank::ShowAt(const FVector& Location)
{
	SetActorLocation(Location, /*bSweep=*/false, nullptr, ETeleportType::TeleportPhysics);
	SetActorHiddenInGame(false);
	SetActorEnableCollision(true);
}
