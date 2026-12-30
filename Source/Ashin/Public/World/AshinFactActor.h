#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "AshinFactActor.generated.h"

class UStaticMeshComponent;

/**
 * An object that changes once and stays changed: a taken item, a cleared barrier.
 * Its state is a fact in UAshinProgressSubsystem, so loading and replaying restore it.
 */
UCLASS(Abstract)
class ASHIN_API AAshinFactActor : public AActor
{
	GENERATED_BODY()

public:
	AAshinFactActor();

	UFUNCTION(BlueprintPure, Category = "Ashin|World")
	bool IsDone() const;

protected:
	virtual void BeginPlay() override;

	/** Records the fact. Returns true only the first time. */
	bool Complete();

	/** Shows the state. bInstant is true after loading: no animation or sound. */
	virtual void ApplyState(bool bDone, bool bInstant);

	/** Place for the visual and sound effect in the Blueprint. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Ashin|World")
	void OnCompleted();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ashin")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ashin")
	FGameplayTag Fact;

private:
	UFUNCTION()
	void HandleProgressRestored();

	UFUNCTION()
	void HandleFactAdded(FGameplayTag AddedFact);
};
