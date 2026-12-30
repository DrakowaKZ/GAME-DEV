#include "Core/Save/AshinTwinStore.h"

#include "Core/Save/AshinSaveStorage.h"
#include "Misc/Crc.h"

// A named namespace: in a unity build unnamed ones clash with names in engine headers.
namespace AshinTwinStoreFile
{
	struct FCopyHeader
	{
		uint32 Magic = 0;
		uint32 Layout = 0;
		int64 Generation = 0;
		uint32 PayloadSize = 0;
		uint32 Checksum = 0;
	};
	static_assert(sizeof(FCopyHeader) == 24, "The header is written to disk as is");

	constexpr uint32 CopyMagic = 0x4E495341; // "ASIN"
	constexpr uint32 CopyLayout = 1;
	constexpr int32 HeaderSize = sizeof(FCopyHeader);

	uint32 ComputeChecksum(int64 Generation, const uint8* Payload, int32 Size)
	{
		const uint32 GenerationCrc = FCrc::MemCrc32(&Generation, sizeof(Generation));
		return FCrc::MemCrc32(Payload, Size, GenerationCrc);
	}

	TArray<uint8> Pack(int64 Generation, const TArray<uint8>& Payload)
	{
		FCopyHeader Header;
		Header.Magic = CopyMagic;
		Header.Layout = CopyLayout;
		Header.Generation = Generation;
		Header.PayloadSize = static_cast<uint32>(Payload.Num());
		Header.Checksum = ComputeChecksum(Generation, Payload.GetData(), Payload.Num());

		TArray<uint8> Bytes;
		Bytes.Append(reinterpret_cast<const uint8*>(&Header), HeaderSize);
		Bytes.Append(Payload);
		return Bytes;
	}

	bool Unpack(const TArray<uint8>& Bytes, int64& OutGeneration, TArray<uint8>& OutPayload)
	{
		if (Bytes.Num() < HeaderSize)
		{
			return false;
		}
		FCopyHeader Header;
		FMemory::Memcpy(&Header, Bytes.GetData(), HeaderSize);

		const int32 PayloadSize = Bytes.Num() - HeaderSize;
		const uint8* Payload = Bytes.GetData() + HeaderSize;
		if (Header.Magic != CopyMagic || Header.Layout != CopyLayout
			|| Header.PayloadSize != static_cast<uint32>(PayloadSize)
			|| Header.Checksum != ComputeChecksum(Header.Generation, Payload, PayloadSize))
		{
			return false;
		}
		OutGeneration = Header.Generation;
		OutPayload.Reset();
		OutPayload.Append(Payload, PayloadSize);
		return true;
	}
}

FAshinTwinStore::FAshinTwinStore(IAshinSaveStorage& InStorage, const FString& InName)
	: Storage(InStorage)
	, Name(InName)
{
}

FAshinTwinStore::FCopy FAshinTwinStore::ReadCopy(const TCHAR* Suffix) const
{
	FCopy Copy;
	Copy.Name = Name + Suffix;
	Copy.bExists = Storage.Exists(Copy.Name);

	TArray<uint8> Bytes;
	Copy.bGood = Copy.bExists && Storage.Read(Copy.Name, Bytes) && AshinTwinStoreFile::Unpack(Bytes, Copy.Generation, Copy.Payload);
	return Copy;
}

EAshinStoreResult FAshinTwinStore::Load(TArray<uint8>& OutPayload) const
{
	const FCopy A = ReadCopy(TEXT("_A"));
	const FCopy B = ReadCopy(TEXT("_B"));
	if (!A.bExists && !B.bExists)
	{
		return EAshinStoreResult::Empty;
	}
	if (!A.bGood && !B.bGood)
	{
		return EAshinStoreResult::Unreadable;
	}
	const bool bUseA = A.bGood && (!B.bGood || A.Generation > B.Generation);
	OutPayload = bUseA ? A.Payload : B.Payload;

	const FCopy& Other = bUseA ? B : A;
	return Other.bExists && !Other.bGood ? EAshinStoreResult::LoadedFromOtherCopy : EAshinStoreResult::Loaded;
}

bool FAshinTwinStore::Save(const TArray<uint8>& Payload)
{
	const FCopy A = ReadCopy(TEXT("_A"));
	const FCopy B = ReadCopy(TEXT("_B"));
	if ((A.bExists || B.bExists) && !A.bGood && !B.bGood)
	{
		return false;
	}
	const bool bKeepA = A.bGood && (!B.bGood || A.Generation > B.Generation);
	const FCopy& Keep = bKeepA ? A : B;
	const FCopy& Target = bKeepA ? B : A;
	const TArray<uint8> Bytes = AshinTwinStoreFile::Pack(Keep.bGood ? Keep.Generation + 1 : 1, Payload);

	TArray<uint8> Written;
	return Storage.Write(Target.Name, Bytes) && Storage.Read(Target.Name, Written) && Written == Bytes;
}

bool FAshinTwinStore::Delete()
{
	bool bDeleted = true;
	for (const TCHAR* Suffix : { TEXT("_A"), TEXT("_B") })
	{
		const FString CopyName = Name + Suffix;
		if (Storage.Exists(CopyName))
		{
			bDeleted &= Storage.Delete(CopyName);
		}
	}
	return bDeleted;
}
