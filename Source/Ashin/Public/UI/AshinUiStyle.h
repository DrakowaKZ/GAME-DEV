#pragma once

#include "CoreMinimal.h"
#include "Fonts/SlateFontInfo.h"
#include "Styling/SlateTypes.h"

/** Colours and fonts shared by all screens. */
namespace AshinUiStyle
{
	/** Dark text and lines. */
	ASHIN_API FLinearColor Ink();

	/** Page background of maps and the journal. */
	ASHIN_API FLinearColor Paper();

	/** Pointer on maps, focus outline. */
	ASHIN_API FLinearColor Accent();

	/** Backing under text over the game picture. */
	ASHIN_API FLinearColor Plate();

	/** Font with the player's text scale applied. */
	ASHIN_API FSlateFontInfo Font(float Size, bool bBold = false);

	/** Dark button with an outline when it has the focus. */
	ASHIN_API FButtonStyle ButtonStyle(bool bFocused);
}
