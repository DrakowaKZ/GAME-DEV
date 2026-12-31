#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AshinFallZone.generated.h"

class UBoxComponent;

/** Water or an abyss: returns Ashin to a safe place. Costs no health and no progress. */
UCLASS()
class ASHIN_API AAshinFallZone : public AActor
{
	GENERATED_BODY()

public:
	AAshinFallZone();

	virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;

protected:
	UPROPERTY(VisibleAnywhere, Category = "Ashin")
	TObjectPtr<UBoxComponent> Box;

	/** Where to return Ashin, for example the dry bank. Empty: the current checkpoint. */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Ashin")
	TObjectPtr<AActor> ReturnPoint;
};
