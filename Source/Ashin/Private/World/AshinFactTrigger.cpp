#include "World/AshinFactTrigger.h"

#include "AshinLog.h"
#include "Components/BoxComponent.h"
#include "Core/Progress/AshinProgressSubsystem.h"
#include "Engine/GameInstance.h"
#include "GameFramework/Pawn.h"

AAshinFactTrigger::AAshinFactTrigger()
{
	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	Box->SetCollisionProfileName(TEXT("Trigger"));
	Box->SetBoxExtent(FVector(50.f, 200.f, 200.f));
	SetRootComponent(Box);
}

void AAshinFactTrigger::BeginPlay()
{
	Super::BeginPlay();
	if (!Fact.IsValid())
	{
		UE_LOG(LogAshin, Error, TEXT("%s has no Fact tag and records nothing"), *GetName());
	}
}

void AAshinFactTrigger::NotifyActorBeginOverlap(AActor* OtherActor)
{
	Super::NotifyActorBeginOverlap(OtherActor);
	const APawn* Pawn = Cast<APawn>(OtherActor);
	if (!Pawn || !Pawn->IsPlayerControlled())
	{
		return;
	}
	if (UAshinProgressSubsystem* Progress = UGameInstance::GetSubsystem<UAshinProgressSubsystem>(GetGameInstance()))
	{
		Progress->AddFact(Fact);
	}
}
