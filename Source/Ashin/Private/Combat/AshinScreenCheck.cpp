#include "Combat/AshinScreenCheck.h"

#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

bool AshinCombat::IsOnScreen(const UWorld& World, const FVector& Point)
{
	const APlayerController* Player = World.GetFirstPlayerController();
	if (!Player)
	{
		return false;
	}
	FVector2D Screen;
	int32 Width = 0;
	int32 Height = 0;
	Player->GetViewportSize(Width, Height);
	return Player->ProjectWorldLocationToScreen(Point, Screen)
		&& Screen.X >= 0.0 && Screen.X <= Width && Screen.Y >= 0.0 && Screen.Y <= Height;
}
