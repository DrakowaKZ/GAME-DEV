#pragma once

#include "CoreMinimal.h"

/**
 * Texts of the interface. They live in Content/Ashin/UI/Text/ST_UI.csv, apart from code and
 * pictures, so an editor or a translator can change them.
 */
namespace AshinUiText
{
	/** Text by key. A missing key is shown on screen as the key itself. */
	ASHIN_API FText Get(const FString& Key);

	/** True when the table has this key. */
	ASHIN_API bool Has(const FString& Key);
}
