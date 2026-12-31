#pragma once

#include "CoreMinimal.h"
#include "World/AshinFactActor.h"
#include "World/AshinInteractable.h"
#include "AshinPickup.generated.h"

/** A story item taken with the Interact button, for example the staff in scene I.01. */
UCLASS()
class ASHIN_API AAshinPickup : public AAshinFactActor, public IAshinInteractable
{
	GENERATED_BODY()

public:
	AAshinPickup();

	virtual bool CanInteract(const APawn* Pawn) const override;
	virtual bool Interact(APawn* Pawn) override;
};
