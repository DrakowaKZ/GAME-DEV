#include "Core/Progress/AshinProgressSubsystem.h"

bool UAshinProgressSubsystem::AddFact(FGameplayTag Fact)
{
	if (!Progress.AddFact(Fact))
	{
		return false;
	}
	OnFactAdded.Broadcast(Fact);
	return true;
}

bool UAshinProgressSubsystem::HasFact(FGameplayTag Fact) const
{
	return Progress.HasFact(Fact);
}

bool UAshinProgressSubsystem::ReachCheckpoint(FGameplayTag Checkpoint)
{
	if (!Progress.SetCheckpoint(Checkpoint))
	{
		return false;
	}
	OnCheckpointReached.Broadcast(Checkpoint);
	return true;
}

bool UAshinProgressSubsystem::EnterScene(FGameplayTag Scene)
{
	if (!Progress.EnterScene(Scene))
	{
		return false;
	}
	OnSceneEntered.Broadcast(Scene);
	return true;
}

void UAshinProgressSubsystem::SetSafeLocation(FVector Location)
{
	Progress.SetSafeLocation(Location);
}

FAshinChapterProgress UAshinProgressSubsystem::GetSnapshot() const
{
	return Progress;
}

void UAshinProgressSubsystem::RestoreSnapshot(const FAshinChapterProgress& Snapshot)
{
	Progress = Snapshot;
	OnProgressRestored.Broadcast();
}
