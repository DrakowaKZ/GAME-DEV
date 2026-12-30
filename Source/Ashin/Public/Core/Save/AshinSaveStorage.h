#pragma once

#include "CoreMinimal.h"

/** Named byte files. Separated from the disk so that save rules can be tested in memory. */
class ASHIN_API IAshinSaveStorage
{
public:
	virtual ~IAshinSaveStorage() = default;

	/** True when a file with this name exists, readable or not. */
	virtual bool Exists(const FString& Name) const = 0;

	/** Reads the whole file. */
	virtual bool Read(const FString& Name, TArray<uint8>& OutBytes) const = 0;

	/** Replaces the whole file. May leave it damaged if interrupted. */
	virtual bool Write(const FString& Name, const TArray<uint8>& Bytes) = 0;

	/** Removes the file. */
	virtual bool Delete(const FString& Name) = 0;
};

/** The platform save folder, through the engine's SaveGame system. */
class ASHIN_API FAshinPlatformSaveStorage final : public IAshinSaveStorage
{
public:
	virtual bool Exists(const FString& Name) const override;
	virtual bool Read(const FString& Name, TArray<uint8>& OutBytes) const override;
	virtual bool Write(const FString& Name, const TArray<uint8>& Bytes) override;
	virtual bool Delete(const FString& Name) override;
};
