#include "World/AshinSceneStart.h"

#include "AshinLog.h"
#include "Core/Progress/AshinProgressSubsystem.h"
#include "Engine/GameInstance.h"

void AAshinSceneStart::BeginPlay()
{
	Super::BeginPlay();
	if (!Scene.IsValid())
	{
		UE_LOG(LogAshin, Error, TEXT("%s has no Scene tag: the game will not continue from this map"), *GetName());
		return;
	}
	if (UAshinProgressSubsystem* Progress = UGameInstance::GetSubsystem<UAshinProgressSubsystem>(GetGameInstance()))
	{
		Progress->EnterScene(Scene);
	}
}
