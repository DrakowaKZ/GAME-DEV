#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "AshinInteractable.generated.h"

class APawn;

UINTERFACE(MinimalAPI)
class UAshinInteractable : public UInterface
{
	GENERATED_BODY()
};

/** Anything that answers the Interact button: an item, a track, the plank, a way sign. */
class ASHIN_API IAshinInteractable
{
	GENERATED_BODY()

public:
	/** False hides the on-screen prompt, for example after the item is taken. */
	virtual bool CanInteract(const APawn* Pawn) const = 0;

	/** Called once per press. Returns true if something happened. */
	virtual bool Interact(APawn* Pawn) = 0;
};
