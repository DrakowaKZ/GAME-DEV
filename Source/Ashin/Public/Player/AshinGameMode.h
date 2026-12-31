#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "AshinGameMode.generated.h"

/** Starts the level with the hero under the player's control. */
UCLASS()
class ASHIN_API AAshinGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AAshinGameMode();
};
