#include "Player/AshinGameMode.h"

#include "Player/AshinCharacter.h"

AAshinGameMode::AAshinGameMode()
{
	DefaultPawnClass = AAshinCharacter::StaticClass();
}
