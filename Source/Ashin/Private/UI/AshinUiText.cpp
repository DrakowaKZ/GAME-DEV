#include "UI/AshinUiText.h"

#include "AshinLog.h"
#include "Internationalization/StringTableCore.h"
#include "Internationalization/StringTableRegistry.h"
#include "Misc/Paths.h"

namespace AshinUiText
{
	static const FName TableId(TEXT("AshinUI"));

	static FStringTableConstPtr FindTable()
	{
		FStringTableConstPtr Table = FStringTableRegistry::Get().FindStringTable(TableId);
		if (!Table.IsValid())
		{
			LOCTABLE_FROMFILE_GAME("AshinUI", "AshinUI", "Ashin/UI/Text/ST_UI.csv");
			Table = FStringTableRegistry::Get().FindStringTable(TableId);
		}
		return Table;
	}

	bool Has(const FString& Key)
	{
		const FStringTableConstPtr Table = FindTable();
		FString Source;
		return Table.IsValid() && Table->GetSourceString(Key, Source);
	}

	FText Get(const FString& Key)
	{
		if (!Has(Key))
		{
			UE_LOG(LogAshin, Error, TEXT("ST_UI.csv has no text '%s'."), *Key);
			return FText::FromString(Key);
		}
		return FText::FromStringTable(TableId, Key);
	}
}
