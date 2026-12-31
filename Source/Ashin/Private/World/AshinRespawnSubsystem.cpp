#include "World/AshinRespawnSubsystem.h"

#include "AshinLog.h"
#include "Core/Progress/AshinProgressSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PawnMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "Kismet/GameplayStatics.h"
#include "World/AshinCheckpoint.h"

void UAshinRespawnSubsystem::RegisterCheckpoint(const AAshinCheckpoint& Checkpoint)
{
	FAshinSafePoint Point;
	Point.Id = Checkpoint.GetCheckpointId();
	Point.Order = Checkpoint.GetOrder();
	Point.Transform = Checkpoint.GetSpawnTransform();
	if (!Points.Register(Point))
	{
		UE_LOG(LogAshin, Error, TEXT("%s: checkpoint tag '%s' is empty or already used in this level"), *Checkpoint.GetName(), *Point.Id.ToString());
	}
}

void UAshinRespawnSubsystem::UnregisterCheckpoint(const AAshinCheckpoint& Checkpoint)
{
	Points.Unregister(Checkpoint.GetCheckpointId());
}

bool UAshinRespawnSubsystem::ReachCheckpoint(FGameplayTag Id)
{
	UAshinProgressSubsystem* Progress = UGameInstance::GetSubsystem<UAshinProgressSubsystem>(GetWorld()->GetGameInstance());
	return Progress && Points.IsForward(Progress->GetSnapshot().Checkpoint, Id) && Progress->ReachCheckpoint(Id);
}

bool UAshinRespawnSubsystem::GetCheckpointTransform(FTransform& OutTransform) const
{
	const UAshinProgressSubsystem* Progress = UGameInstance::GetSubsystem<UAshinProgressSubsystem>(GetWorld()->GetGameInstance());
	const FAshinSafePoint* Point = Progress ? Points.Find(Progress->GetSnapshot().Checkpoint) : nullptr;
	if (!Point)
	{
		return false;
	}
	OutTransform = Point->Transform;
	return true;
}

void UAshinRespawnSubsystem::ResumeAt(const AAshinCheckpoint& Checkpoint)
{
	const UAshinProgressSubsystem* Progress = UGameInstance::GetSubsystem<UAshinProgressSubsystem>(GetWorld()->GetGameInstance());
	if (!Progress || !Checkpoint.GetCheckpointId().IsValid() || Progress->GetSnapshot().Checkpoint != Checkpoint.GetCheckpointId())
	{
		return;
	}
	// The hero is created before the actors of the map begin play. Without one there is nobody to move.
	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	if (APawn* Pawn = Player ? Player->GetPawn() : nullptr)
	{
		Respawn(Pawn);
	}
}

bool UAshinRespawnSubsystem::Respawn(APawn* Pawn, const AActor* ReturnPoint)
{
	if (!Pawn)
	{
		return false;
	}

	FTransform Target;
	if (ReturnPoint)
	{
		Target = ReturnPoint->GetActorTransform();
	}
	else if (!GetCheckpointTransform(Target))
	{
		const AActor* Start = UGameplayStatics::GetActorOfClass(this, APlayerStart::StaticClass());
		if (!Start)
		{
			UE_LOG(LogAshin, Error, TEXT("No checkpoint reached and no PlayerStart: %s cannot respawn"), *Pawn->GetName());
			return false;
		}
		Target = Start->GetActorTransform();
	}

	if (UPawnMovementComponent* Movement = Pawn->GetMovementComponent())
	{
		Movement->StopMovementImmediately();
	}
	if (!Pawn->TeleportTo(Target.GetLocation(), Target.Rotator()))
	{
		UE_LOG(LogAshin, Error, TEXT("Respawn point at %s is blocked"), *Target.GetLocation().ToString());
		return false;
	}
	OnRespawned.Broadcast(Pawn);
	return true;
}
