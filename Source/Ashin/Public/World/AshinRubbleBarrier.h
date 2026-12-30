#pragma once

#include "CoreMinimal.h"
#include "World/AshinFactActor.h"
#include "AshinRubbleBarrier.generated.h"

/** Loose rubble that blocks the path until the staff hits it. */
UCLASS()
class ASHIN_API AAshinRubbleBarrier : public AAshinFactActor
{
	GENERATED_BODY()

public:
	/** Called by the staff attack. Returns true if this hit cleared the path. */
	UFUNCTION(BlueprintCallable, Category = "Ashin|World")
	bool HitByStaff();
};
