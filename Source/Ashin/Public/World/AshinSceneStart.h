#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerStart.h"
#include "GameplayTagContainer.h"
#include "AshinSceneStart.generated.h"

/** Beginning of a scene. Records which scene the player is in, so that "Continue" opens the right map. */
UCLASS()
class ASHIN_API AAshinSceneStart : public APlayerStart
{
	GENERATED_BODY()

protected:
	virtual void BeginPlay() override;

	/** Scene of this map, for example act1.scene02. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ashin")
	FGameplayTag Scene;
};
