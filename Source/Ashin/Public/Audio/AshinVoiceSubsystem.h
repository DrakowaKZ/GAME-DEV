#pragma once

#include "Containers/Ticker.h"
#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "AshinVoiceSubsystem.generated.h"

class UAudioComponent;
class USoundBase;

/** One spoken text. The row name is the line id, for example i06_elder_01. */
USTRUCT(BlueprintType)
struct ASHIN_API FAshinVoiceLine : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Voice")
	FText Speaker;

	/** Exactly what is said. Shown as the subtitle. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Voice")
	FText Text;

	/** Empty when the line has not been recorded: it is then shown for the time it takes to read. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Voice")
	TObjectPtr<USoundBase> Sound;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FAshinVoiceLineStarted, FName, LineId, const FAshinVoiceLine&, Line);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAshinVoiceLineEnded, FName, LineId);

/**
 * Plays one voice line at a time and tells the interface which subtitle to show.
 * A line and its subtitle wait while the game is paused, unless the line was started during the pause:
 * a card that pauses the game before it speaks is heard to the end.
 */
UCLASS(Config = GameUserSettings)
class ASHIN_API UAshinVoiceSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** Starts a line. A line already running is replaced, without OnLineEnded. Returns false for an unknown row. */
	UFUNCTION(BlueprintCallable, Category = "Ashin|Voice")
	bool PlayLine(const FDataTableRowHandle& Line);

	/** Ends the current line at once: the player skipped it or closed the card. */
	UFUNCTION(BlueprintCallable, Category = "Ashin|Voice")
	void SkipLine();

	/** 0 turns the voices off; subtitles still run for the length of the line. Saved in the user settings. */
	UFUNCTION(BlueprintCallable, Category = "Ashin|Voice")
	void SetVoiceVolume(float Volume);

	UFUNCTION(BlueprintPure, Category = "Ashin|Voice")
	float GetVoiceVolume() const { return VoiceVolume; }

	/** The line being spoken, or None. */
	UFUNCTION(BlueprintPure, Category = "Ashin|Voice")
	FName GetCurrentLine() const { return CurrentLine; }

	/** Seconds a line without a recording stays on screen. */
	static float ReadingSeconds(int32 CharacterCount);

	/** Show the subtitle, replacing any earlier one. */
	UPROPERTY(BlueprintAssignable, Category = "Ashin|Voice")
	FAshinVoiceLineStarted OnLineStarted;

	/** Hide the subtitle. */
	UPROPERTY(BlueprintAssignable, Category = "Ashin|Voice")
	FAshinVoiceLineEnded OnLineEnded;

	/** Counts down the current line and ends it when its time is up. Called every frame. */
	void AdvanceLine(float DeltaSeconds, bool bGamePaused);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	bool Tick(float DeltaSeconds);
	bool IsGamePaused() const;

	/** Silences the current line without telling anyone. */
	void ClearLine();

	UPROPERTY(Config)
	float VoiceVolume = 1.f;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> Voice;

	FName CurrentLine;
	float SecondsLeft = 0.f;
	bool bRunsWhilePaused = false;
	FTSTicker::FDelegateHandle TickHandle;
};
