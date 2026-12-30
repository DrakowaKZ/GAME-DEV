#include "Core/Save/AshinSaveStorage.h"

#include "Kismet/GameplayStatics.h"

namespace
{
	constexpr int32 SaveUserIndex = 0;
}

bool FAshinPlatformSaveStorage::Exists(const FString& Name) const
{
	return UGameplayStatics::DoesSaveGameExist(Name, SaveUserIndex);
}

bool FAshinPlatformSaveStorage::Read(const FString& Name, TArray<uint8>& OutBytes) const
{
	return UGameplayStatics::LoadDataFromSlot(OutBytes, Name, SaveUserIndex);
}

bool FAshinPlatformSaveStorage::Write(const FString& Name, const TArray<uint8>& Bytes)
{
	return UGameplayStatics::SaveDataToSlot(Bytes, Name, SaveUserIndex);
}

bool FAshinPlatformSaveStorage::Delete(const FString& Name)
{
	return UGameplayStatics::DeleteGameInSlot(Name, SaveUserIndex);
}
