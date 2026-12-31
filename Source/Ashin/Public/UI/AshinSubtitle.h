#pragma once

#include "Blueprint/UserWidget.h"
#include "CoreMinimal.h"
#include "AshinSubtitle.generated.h"

/** What is being said, on a plate at the bottom of the screen. */
UCLASS()
class ASHIN_API UAshinSubtitle : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Fills the plate. Call once, before adding the widget to the viewport. */
	void Setup(const FText& Speaker, const FText& Text);
};
