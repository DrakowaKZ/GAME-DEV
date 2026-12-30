#include "Audio/AshinVoiceSubsystem.h"

#include "AshinLog.h"
#include "Components/AudioComponent.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"

namespace AshinVoice
{
	constexpr float ReadingCharactersPerSecond = 15.f;
	constexpr float MinReadingSeconds = 2.f;
}

float UAshinVoiceSubsystem::ReadingSeconds(int32 CharacterCount)
{
	return FMath::Max(AshinVoice::MinReadingSeconds, CharacterCount / AshinVoice::ReadingCharactersPerSecond);
}

bool UAshinVoiceSubsystem::PlayLine(const FDataTableRowHandle& Line)
{
	const FAshinVoiceLine* Row = Line.DataTable
		? Line.DataTable->FindRow<FAshinVoiceLine>(Line.RowName, TEXT("PlayLine"), /*bWarnIfRowMissing=*/false)
		: nullptr;
	if (!Row)
	{
		UE_LOG(LogAshin, Warning, TEXT("No voice line '%s' in %s."), *Line.RowName.ToString(), *GetNameSafe(Line.DataTable));
		return false;
	}

	ClearLine();
	CurrentLine = Line.RowName;

	float Seconds = ReadingSeconds(Row->Text.ToString().Len());
	if (Row->Sound)
	{
		Seconds = Row->Sound->GetDuration();
		if (VoiceVolume > 0.f)
		{
			Voice = UGameplayStatics::SpawnSound2D(GetGameInstance(), Row->Sound, VoiceVolume);
		}
	}
	GetGameInstance()->GetTimerManager().SetTimer(EndTimer, this, &UAshinVoiceSubsystem::SkipLine, Seconds, /*bLoop=*/false);

	OnLineStarted.Broadcast(CurrentLine, *Row);
	return true;
}

void UAshinVoiceSubsystem::SkipLine()
{
	const FName Ended = CurrentLine;
	ClearLine();
	if (!Ended.IsNone())
	{
		OnLineEnded.Broadcast(Ended);
	}
}

void UAshinVoiceSubsystem::SetVoiceVolume(float Volume)
{
	VoiceVolume = FMath::Clamp(Volume, 0.f, 1.f);
	if (Voice)
	{
		Voice->SetVolumeMultiplier(VoiceVolume);
	}
	SaveConfig();
}

void UAshinVoiceSubsystem::Deinitialize()
{
	ClearLine();
	Super::Deinitialize();
}

void UAshinVoiceSubsystem::ClearLine()
{
	if (Voice)
	{
		Voice->Stop();
		Voice = nullptr;
	}
	GetGameInstance()->GetTimerManager().ClearTimer(EndTimer);
	CurrentLine = NAME_None;
}
