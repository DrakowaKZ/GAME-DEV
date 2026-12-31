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

private:
	UPROPERTY(Config)
	float TextScale = 1.0f;
};
