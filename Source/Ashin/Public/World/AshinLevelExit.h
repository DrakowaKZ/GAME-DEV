#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "AshinLevelExit.generated.h"

class UBoxComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FAshinOnExitLocked);

/** End of a scene: opens the next map, where Ashin begins at its PlayerStart. Progress lives in the game instance and stays. */
UCLASS()
class ASHIN_API AAshinLevelExit : public AActor
{
	GENERATED_BODY()

public:
	AAshinLevelExit();

	virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;

	/** Ashin came to the exit without all RequiredFacts: the place for a hint. */
	UPROPERTY(BlueprintAssignable, Category = "Ashin|World")
	FAshinOnExitLocked OnLocked;

protected:
	UPROPERTY(VisibleAnywhere, Category = "Ashin")
	TObjectPtr<UBoxComponent> Box;

	/** Package of the next map, for example /Game/Ashin/Maps/Act1/L_Act1_02. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ashin")
	FName NextMap;

	/** The way on opens when all of these are recorded, for example both tales in scene I.04. Empty: always open. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ashin")
	FGameplayTagContainer RequiredFacts;

private:
	bool bOpening = false;
};
