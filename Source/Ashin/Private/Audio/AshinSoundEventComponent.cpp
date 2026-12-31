#include "Audio/AshinSoundEventComponent.h"

#include "AshinLog.h"
#include "Audio/AshinSoundBank.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

UAshinSoundEventComponent::UAshinSoundEventComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UAshinSoundEventComponent::BeginPlay()
{
	Super::BeginPlay();
	if (!Bank)
	{
		Bank = UAshinSoundBank::LoadAct1();
	}
}

void UAshinSoundEventComponent::PlayEvent(FGameplayTag Event)
{
	if (!Bank)
	{
		return; // Reported once by LoadAct1.
	}
	const FAshinSoundEvent* Entry = Bank->FindEvent(Event);
	const int32* LastTake = LastTakes.Find(Event);
	const int32 Take = Entry
		? UAshinSoundBank::PickTake(Entry->Takes.Num(), LastTake ? *LastTake : INDEX_NONE, FMath::FRand())
		: INDEX_NONE;
	USoundBase* Sound = Take != INDEX_NONE ? Entry->Takes[Take].Get() : nullptr;
	const AActor* Owner = GetOwner();
	if (!Sound || !Owner)
	{
		bool bAlreadyReported = false;
		ReportedMissing.Add(Event, &bAlreadyReported);
		if (!bAlreadyReported)
		{
			UE_LOG(LogAshin, Warning, TEXT("%s has no sound for event '%s'."), *GetNameSafe(Owner), *Event.ToString());
		}
		return;
	}

	LastTakes.Add(Event, Take);
	UGameplayStatics::PlaySoundAtLocation(this, Sound, Owner->GetActorLocation());
}
