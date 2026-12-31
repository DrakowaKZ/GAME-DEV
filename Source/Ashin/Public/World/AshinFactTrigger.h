#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "AshinFactTrigger.generated.h"

class UBoxComponent;

/** Records a fact when Ashin walks in, for example the roll learned on the flat ground of scene I.03. */
UCLASS()
class ASHIN_API AAshinFactTrigger : public AActor
{
	GENERATED_BODY()

public:
	AAshinFactTrigger();

	virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, Category = "Ashin")
	TObjectPtr<UBoxComponent> Box;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ashin")
	FGameplayTag Fact;
};
