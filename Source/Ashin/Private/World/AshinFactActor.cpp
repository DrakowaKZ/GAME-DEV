#include "World/AshinFactActor.h"

#include "AshinLog.h"
#include "Components/StaticMeshComponent.h"
#include "Core/Progress/AshinProgressSubsystem.h"
#include "Engine/GameInstance.h"

AAshinFactActor::AAshinFactActor()
{
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
}

void AAshinFactActor::BeginPlay()
{
	Super::BeginPlay();
	if (!Fact.IsValid())
	{
		UE_LOG(LogAshin, Error, TEXT("%s has no Fact tag: its state will not be saved"), *GetName());
	}
	if (UAshinProgressSubsystem* Progress = UGameInstance::GetSubsystem<UAshinProgressSubsystem>(GetGameInstance()))
	{
		Progress->OnProgressRestored.AddDynamic(this, &AAshinFactActor::HandleProgressRestored);
		Progress->OnFactAdded.AddDynamic(this, &AAshinFactActor::HandleFactAdded);
	}
	ApplyState(IsDone(), /*bInstant=*/true);
}

bool AAshinFactActor::IsDone() const
{
	const UAshinProgressSubsystem* Progress = UGameInstance::GetSubsystem<UAshinProgressSubsystem>(GetGameInstance());
	return Progress && Progress->HasFact(Fact);
}

bool AAshinFactActor::Complete()
{
	UAshinProgressSubsystem* Progress = UGameInstance::GetSubsystem<UAshinProgressSubsystem>(GetGameInstance());
	return Progress && Progress->AddFact(Fact);
}

void AAshinFactActor::ApplyState(bool bDone, bool bInstant)
{
	SetActorHiddenInGame(bDone);
	SetActorEnableCollision(!bDone);
	if (bDone && !bInstant)
	{
		OnCompleted();
	}
}

void AAshinFactActor::HandleProgressRestored()
{
	ApplyState(IsDone(), /*bInstant=*/true);
}

void AAshinFactActor::HandleFactAdded(FGameplayTag AddedFact)
{
	if (AddedFact == Fact)
	{
		ApplyState(/*bDone=*/true, /*bInstant=*/false);
	}
}
