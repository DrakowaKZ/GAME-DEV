#include "World/AshinLevelExit.h"

#include "AshinLog.h"
#include "Components/BoxComponent.h"
#include "Core/Progress/AshinProgressSubsystem.h"
#include "Engine/GameInstance.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"

AAshinLevelExit::AAshinLevelExit()
{
	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	Box->SetCollisionProfileName(TEXT("Trigger"));
	Box->SetBoxExtent(FVector(50.f, 200.f, 300.f));
	SetRootComponent(Box);
}

void AAshinLevelExit::NotifyActorBeginOverlap(AActor* OtherActor)
{
	Super::NotifyActorBeginOverlap(OtherActor);
	const APawn* Pawn = Cast<APawn>(OtherActor);
	if (bOpening || !Pawn || !Pawn->IsPlayerControlled())
	{
		return;
	}
	const UAshinProgressSubsystem* Progress = UGameInstance::GetSubsystem<UAshinProgressSubsystem>(GetGameInstance());
	if (Progress && !Progress->GetSnapshot().Facts.HasAllExact(RequiredFacts))
	{
		OnLocked.Broadcast();
		return;
	}
	if (NextMap.IsNone() || !FPackageName::DoesPackageExist(NextMap.ToString()))
	{
		UE_LOG(LogAshin, Error, TEXT("%s: map '%s' does not exist, Ashin stays here"), *GetName(), *NextMap.ToString());
		return;
	}
	bOpening = true;
	UGameplayStatics::OpenLevel(this, NextMap);
}
