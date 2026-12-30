#pragma once

#include "CoreMinimal.h"

class IAshinSaveStorage;

/** What a load found. */
enum class EAshinStoreResult : uint8
{
	/** Neither copy exists. */
	Empty,
	/** The newest copy is good. */
	Loaded,
	/** One copy is damaged; the other one was used. */
	LoadedFromOtherCopy,
	/** Something exists, but no copy can be read. */
	Unreadable
};

/**
 * Keeps one record in two files. A save always replaces the older or damaged copy and reads it
 * back, so the last good copy stays untouched until the next one is proven good.
 * Spec: section 4, "Состояние и сохранение", row "Восстановление".
 */
class ASHIN_API FAshinTwinStore
{
public:
	/** The storage must outlive the store. */
	FAshinTwinStore(IAshinSaveStorage& InStorage, const FString& InName);

	/** Returns the newest good copy. OutPayload is changed only on success. */
	EAshinStoreResult Load(TArray<uint8>& OutPayload) const;

	/**
	 * Writes the next copy and verifies it. Returns false when the write did not succeed, or when
	 * only unreadable copies exist: those are left for the player to decide about.
	 */
	bool Save(const TArray<uint8>& Payload);

	/** Removes both copies. */
	bool Delete();

private:
	struct FCopy
	{
		FString Name;
		bool bExists = false;
		bool bGood = false;
		int64 Generation = 0;
		TArray<uint8> Payload;
	};

	FCopy ReadCopy(const TCHAR* Suffix) const;

	IAshinSaveStorage& Storage;
	FString Name;
};
