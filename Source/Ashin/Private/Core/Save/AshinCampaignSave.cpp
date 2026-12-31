#include "Core/Save/AshinCampaignSave.h"

void FAshinCampaignRecord::CaptureCampaign(const FAshinChapterProgress& Progress)
{
	Campaign = Progress;
}

void FAshinCampaignRecord::CaptureReplay(const FAshinChapterProgress& Progress)
{
	Replay = Progress;
	for (const FGameplayTag& Fact : Progress.Facts)
	{
		if (IsCard(Fact.ToString()))
		{
			Campaign.AddFact(Fact);
		}
	}
}

bool FAshinCampaignRecord::CanReplay(const FString& Act) const
{
	const FString Completed = Act + TEXT(".completed");
	for (const FGameplayTag& Fact : Campaign.Facts)
	{
		if (Fact.ToString() == Completed)
		{
			return true;
		}
	}
	return false;
}

void FAshinCampaignRecord::BeginReplay(const FString& Act)
{
	Replay = FAshinChapterProgress();
	for (const FGameplayTag& Fact : Campaign.Facts)
	{
		if (IsFromEarlierAct(Fact.ToString(), Act))
		{
			Replay.AddFact(Fact);
		}
	}
	bReplayStarted = true;
}

bool FAshinCampaignRecord::IsCard(const FString& Fact)
{
	return Fact.Contains(TEXT(".card."));
}

bool FAshinCampaignRecord::IsFromEarlierAct(const FString& Fact, const FString& Act)
{
	FString FactAct;
	FString Rest;
	return Fact.Split(TEXT("."), &FactAct, &Rest) && FactAct < Act;
}
