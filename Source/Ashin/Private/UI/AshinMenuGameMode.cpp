#include "UI/AshinMenuGameMode.h"

#include "AshinLog.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "UI/AshinMenuSubsystem.h"

AAshinMenuGameMode::AAshinMenuGameMode()
{
	DefaultPawnClass = nullptr;
	HUDClass = nullptr;
}

void AAshinMenuGameMode::BeginPlay()
{
	Super::BeginPlay();
	const ULocalPlayer* Player = GetWorld()->GetFirstLocalPlayerFromController();
	if (!Player)
	{
		UE_LOG(LogAshin, Error, TEXT("The start menu needs a local player."));
		return;
	}
	Player->GetSubsystem<UAshinMenuSubsystem>()->ShowStartMenu();
}
