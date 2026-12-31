#pragma once

#include "CoreMinimal.h"
#include "World/AshinPickup.h"
#include "AshinInspectable.generated.h"

/** Something Ashin looks at once with the Interact button and leaves in place: a track, an illustration by the hearth. */
UCLASS()
class ASHIN_API AAshinInspectable : public AAshinPickup
{
	GENERATED_BODY()

protected:
	virtual void ApplyState(bool bDone, bool bInstant) override;
};
