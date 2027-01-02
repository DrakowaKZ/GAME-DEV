#include "Core/Progress/AshinChapterProgress.h"

bool FAshinChapterProgress::AddFact(const FGameplayTag& Fact)
{
	if (!Fact.IsValid() || Facts.HasTagExact(Fact))
	{
		return false;
	}
	Facts.AddTag(Fact);
	return true;
}

bool FAshinChapterProgress::HasFact(const FGameplayTag& Fact) const
{
	return Facts.HasTagExact(Fact);
}

bool FAshinChapterProgress::SetCheckpoint(const FGameplayTag& NewCheckpoint)
{
	if (!NewCheckpoint.IsValid() || NewCheckpoint == Checkpoint)
	{
		return false;
	}
	Checkpoint = NewCheckpoint;
	return true;
}

bool FAshinChapterProgress::EnterScene(const FGameplayTag& NewScene)
{
	if (!NewScene.IsValid() || NewScene == Scene)
	{
		return false;
	}
	Scene = NewScene;
	SafeLocation = FVector::ZeroVector;
	bHasSafeLocation = false;
	return true;
}

void FAshinChapterProgress::SetSafeLocation(const FVector& Location)
{
	SafeLocation = Location;
	bHasSafeLocation = true;
}
