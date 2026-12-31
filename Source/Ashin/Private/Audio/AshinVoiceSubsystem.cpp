#include "Audio/AshinVoiceSubsystem.h"

#include "AshinLog.h"
#include "Components/AudioComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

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
	bRunsWhilePaused = IsGamePaused();
	SecondsLeft = ReadingSeconds(Row->Text.ToString().Len());
	if (Row->Sound)
	{
		SecondsLeft = Row->Sound->GetDuration();
		if (VoiceVolume > 0.f)
		{
			Voice = UGameplayStatics::CreateSound2D(GetGameInstance(), Row->Sound, VoiceVolume);
			if (Voice)
			{
				// Only interface sounds are heard while the game is paused.
				Voice->bIsUISound = bRunsWhilePaused;
				Voice->Play();
			}
		}
	}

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

void UAshinVoiceSubsystem::AdvanceLine(float DeltaSeconds, bool bGamePaused)
{
	if (CurrentLine.IsNone() || (bGamePaused && !bRunsWhilePaused))
	{
		return;
	}

	SecondsLeft -= DeltaSeconds;
	if (SecondsLeft <= 0.f)
	{
		SkipLine();
	}
}

bool UAshinVoiceSubsystem::Tick(float DeltaSeconds)
{
	AdvanceLine(DeltaSeconds, IsGamePaused());
	return true;
}

bool UAshinVoiceSubsystem::IsGamePaused() const
{
	const UWorld* World = GetGameInstance()->GetWorld();
	return World && World->IsPaused();
}

void UAshinVoiceSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	// Not a game timer: those stop during a pause.
	TickHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UAshinVoiceSubsystem::Tick));
}

void UAshinVoiceSubsystem::Deinitialize()
{
	FTSTicker::GetCoreTicker().RemoveTicker(TickHandle);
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
	CurrentLine = NAME_None;
}
