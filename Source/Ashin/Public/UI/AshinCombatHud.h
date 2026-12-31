#pragma once

#include "Blueprint/UserWidget.h"
#include "CoreMinimal.h"
#include "AshinCombatHud.generated.h"

class UAshinCombatComponent;
class UAshinInputPrompt;
class UImage;

/** How one health division is drawn. */
enum class EAshinHealthMark : uint8
{
	Full,
	Empty,
	/** Taken by the last hit, shown for a moment. */
	JustLost
};

/**
 * Health divisions and combat prompts, on the screen only during a fight.
 * Spec: section 2, "Интерфейс", and check PR-11.
 */
UCLASS()
class ASHIN_API UAshinCombatHud : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Follows this hero's health. Call once, before adding the widget to the viewport. */
	void Setup(UAshinCombatComponent& InHero);

	/** Mark of a division. Previous is the health before the last hit; bFresh is true for a moment after it. */
	static EAshinHealthMark MarkFor(int32 Division, int32 Current, int32 Previous, bool bFresh);

protected:
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	UFUNCTION()
	void HandleHealthChanged(int32 Current, int32 Max);

	UFUNCTION()
	void HandleInCombatChanged(bool bInCombat);

	void DrawHealth();
	void ShowPrompts();
	bool IsHitFresh() const;

	TWeakObjectPtr<UAshinCombatComponent> Hero;

	UPROPERTY()
	TArray<TObjectPtr<UImage>> Divisions;

	UPROPERTY()
	TObjectPtr<UAshinInputPrompt> StaffPrompt;

	UPROPERTY()
	TObjectPtr<UAshinInputPrompt> RollPrompt;

	int32 ShownHealth = 0;
	int32 PreviousHealth = 0;
	/** Game time of the last hit, so a pause holds the mark. */
	double HitTime = 0.0;
	bool bHit = false;
};
