#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "AshinMenuGameMode.generated.h"

/**
 * Shows the start menu in an empty level, without a hero:
 * /Engine/Maps/Entry?game=/Script/Ashin.AshinMenuGameMode
 */
UCLASS()
class ASHIN_API AAshinMenuGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AAshinMenuGameMode();

protected:
	virtual void BeginPlay() override;
};
