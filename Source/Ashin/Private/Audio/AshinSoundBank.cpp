#include "Audio/AshinSoundBank.h"

#include "AshinLog.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"
#include "Sound/SoundBase.h"

UAshinSoundBank* UAshinSoundBank::LoadAct1()
{
	const TCHAR* Package = TEXT("/Game/Ashin/Audio/DA_Act1Sounds");
	if (!FPackageName::DoesPackageExist(Package))
	{
		UE_LOG(LogAshin, Warning, TEXT("%s is missing, the game is silent. Run tools/import/import_act1_audio.py."), Package);
		return nullptr;
	}
	return LoadObject<UAshinSoundBank>(nullptr, Package);
}

void UAshinSoundBank::PlayInterface(const UObject* WorldContext, FGameplayTag Event) const
{
	const FAshinSoundEvent* Entry = FindEvent(Event);
	const int32 Take = Entry ? PickTake(Entry->Takes.Num(), INDEX_NONE, FMath::FRand()) : INDEX_NONE;
	if (Take != INDEX_NONE && Entry->Takes[Take])
	{
		UGameplayStatics::PlaySound2D(WorldContext, Entry->Takes[Take]);
	}
}

const FAshinSoundEvent* UAshinSoundBank::FindEvent(FGameplayTag Event) const
{
	return Event.IsValid()
		? Events.FindByPredicate([Event](const FAshinSoundEvent& Entry) { return Entry.Event == Event; })
		: nullptr;
}

int32 UAshinSoundBank::PickTake(int32 TakeCount, int32 LastTake, float Random01)
{
	if (TakeCount <= 0)
	{
		return INDEX_NONE;
	}

	const bool bSkipLast = TakeCount > 1 && LastTake >= 0 && LastTake < TakeCount;
	const int32 Choices = bSkipLast ? TakeCount - 1 : TakeCount;
	const int32 Pick = FMath::Clamp(FMath::FloorToInt32(Random01 * Choices), 0, Choices - 1);
	return bSkipLast && Pick >= LastTake ? Pick + 1 : Pick;
}
