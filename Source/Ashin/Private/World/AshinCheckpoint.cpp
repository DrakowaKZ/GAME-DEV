#include "World/AshinCheckpoint.h"

#include "Components/ArrowComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "World/AshinRespawnSubsystem.h"

AAshinCheckpoint::AAshinCheckpoint()
{
	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	Box->SetCollisionProfileName(TEXT("Trigger"));
	Box->SetBoxExtent(FVector(100.f, 200.f, 200.f));
	SetRootComponent(Box);

	SpawnPoint = CreateDefaultSubobject<UArrowComponent>(TEXT("SpawnPoint"));
	SpawnPoint->SetupAttachment(Box);
}

FTransform AAshinCheckpoint::GetSpawnTransform() const
{
	return FTransform(SpawnPoint->GetComponentRotation(), SpawnPoint->GetComponentLocation());
}

void AAshinCheckpoint::BeginPlay()
{
	Super::BeginPlay();
	if (UAshinRespawnSubsystem* Respawn = GetWorld()->GetSubsystem<UAshinRespawnSubsystem>())
	{
		Respawn->RegisterCheckpoint(*this);
		Respawn->ResumeAt(*this);
	}
}

void AAshinCheckpoint::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UAshinRespawnSubsystem* Respawn = GetWorld()->GetSubsystem<UAshinRespawnSubsystem>())
	{
		Respawn->UnregisterCheckpoint(*this);
	}
	Super::EndPlay(EndPlayReason);
}

void AAshinCheckpoint::NotifyActorBeginOverlap(AActor* OtherActor)
{
	Super::NotifyActorBeginOverlap(OtherActor);
	const APawn* Pawn = Cast<APawn>(OtherActor);
	if (!Pawn || !Pawn->IsPlayerControlled())
	{
		return;
	}
	if (UAshinRespawnSubsystem* Respawn = GetWorld()->GetSubsystem<UAshinRespawnSubsystem>())
	{
		Respawn->ReachCheckpoint(CheckpointId);
	}
}
