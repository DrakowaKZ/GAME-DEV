#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AshinLevelExit.generated.h"

class UBoxComponent;

/** End of a scene: opens the next map, where Ashin begins at its PlayerStart. Progress lives in the game instance and stays. */
UCLASS()
class ASHIN_API AAshinLevelExit : public AActor
{
	GENERATED_BODY()

public:
	AAshinLevelExit();

	virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;

protected:
	UPROPERTY(VisibleAnywhere, Category = "Ashin")
	TObjectPtr<UBoxComponent> Box;

	/** Package of the next map, for example /Game/Ashin/Maps/Act1/L_Act1_02. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ashin")
	FName NextMap;

private:
	bool bOpening = false;
};
