#include "Core/Save/AshinSaveStorage.h"

#include "Kismet/GameplayStatics.h"

// A named namespace: in a unity build unnamed ones clash with names in engine headers.
namespace AshinSaveStorage
{
	constexpr int32 SaveUserIndex = 0;
}

bool FAshinPlatformSaveStorage::Exists(const FString& Name) const
{
	return UGameplayStatics::DoesSaveGameExist(Name, AshinSaveStorage::SaveUserIndex);
}

bool FAshinPlatformSaveStorage::Read(const FString& Name, TArray<uint8>& OutBytes) const
{
	return UGameplayStatics::LoadDataFromSlot(OutBytes, Name, AshinSaveStorage::SaveUserIndex);
}

bool FAshinPlatformSaveStorage::Write(const FString& Name, const TArray<uint8>& Bytes)
{
	return UGameplayStatics::SaveDataToSlot(Bytes, Name, AshinSaveStorage::SaveUserIndex);
}

bool FAshinPlatformSaveStorage::Delete(const FString& Name)
{
	return UGameplayStatics::DeleteGameInSlot(Name, AshinSaveStorage::SaveUserIndex);
}
