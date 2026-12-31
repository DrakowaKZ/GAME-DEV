#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "AshinUiSettings.generated.h"

/** Player's interface settings. Kept apart from save slots, in GameUserSettings.ini. */
UCLASS(Config = GameUserSettings)
class ASHIN_API UAshinUiSettings : public UObject
{
	GENERATED_BODY()

public:
	/** Current settings. */
	static UAshinUiSettings& Get();

	/** Text size, 1 to 1.5. */
	float GetTextScale() const;

	/** Changes the text size within 1 to 1.5. Call SaveConfig to keep it. */
	void SetTextScale(float NewScale);

	/** Next text size: 100, 125, 150, then 100 again. */
	void StepTextScale();

	/** Assist mode. UAshinMenuSubsystem passes a change on to the hero and the arenas. */
	bool IsAssistOn() const { return bAssist; }
	void SetAssist(bool bOn) { bAssist = bOn; }

	bool AreSubtitlesOn() const { return bSubtitles; }
	void SetSubtitles(bool bOn) { bSubtitles = bOn; }

private:
	UPROPERTY(Config)
	float TextScale = 1.0f;

	UPROPERTY(Config)
	bool bAssist = false;

	UPROPERTY(Config)
	bool bSubtitles = true;
};
