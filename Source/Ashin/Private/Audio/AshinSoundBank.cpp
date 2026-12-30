#include "Audio/AshinSoundBank.h"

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
