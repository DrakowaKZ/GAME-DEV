#include "World/AshinFallZone.h"

#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "TimerManager.h"
#include "World/AshinRespawnSubsystem.h"

AAshinFallZone::AAshinFallZone()
{
	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	Box->SetCollisionProfileName(TEXT("Trigger"));
	Box->SetBoxExtent(FVector(500.f, 500.f, 50.f));
	SetRootComponent(Box);
}

void AAshinFallZone::NotifyActorBeginOverlap(AActor* OtherActor)
{
	Super::NotifyActorBeginOverlap(OtherActor);
	APawn* Pawn = Cast<APawn>(OtherActor);
	if (!Pawn || !Pawn->IsPlayerControlled())
	{
		return;
	}
	// The overlap arrives in the middle of the pawn's own move, which would overwrite a teleport.
	TWeakObjectPtr<APawn> WeakPawn = Pawn;
	GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this, WeakPawn]()
	{
		UAshinRespawnSubsystem* Respawn = GetWorld()->GetSubsystem<UAshinRespawnSubsystem>();
		if (Respawn && WeakPawn.IsValid())
		{
			Respawn->Respawn(WeakPawn.Get(), ReturnPoint);
		}
	}));
}
