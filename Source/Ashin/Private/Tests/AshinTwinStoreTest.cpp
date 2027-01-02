#include "Core/Save/AshinSaveStorage.h"
#include "Core/Save/AshinTwinStore.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace AshinTwinStoreTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

	/** Files in memory. Can stop halfway through a write, as a crash or a full disk would. */
	class FMemoryStorage final : public IAshinSaveStorage
	{
	public:
		TMap<FString, TArray<uint8>> Files;
		bool bInterruptWrites = false;

		virtual bool Exists(const FString& Name) const override { return Files.Contains(Name); }

		virtual bool Read(const FString& Name, TArray<uint8>& OutBytes) const override
		{
			const TArray<uint8>* Found = Files.Find(Name);
			if (Found)
			{
				OutBytes = *Found;
			}
			return Found != nullptr;
		}

		virtual bool Write(const FString& Name, const TArray<uint8>& Bytes) override
		{
			TArray<uint8> Stored = Bytes;
			if (bInterruptWrites)
			{
				Stored.SetNum(Bytes.Num() / 2);
			}
			Files.Add(Name, Stored);
			return true; // The caller must notice the damage itself.
		}

		virtual bool Delete(const FString& Name) override { return Files.Remove(Name) > 0; }
	};

	TArray<uint8> Payload(uint8 Value)
	{
		TArray<uint8> Bytes;
		Bytes.Add(Value);
		Bytes.Add(static_cast<uint8>(Value + 1));
		return Bytes;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinTwinStoreNewestTest, "Ashin.Save.NewestCopyIsLoaded", AshinTwinStoreTest::Flags)

bool FAshinTwinStoreNewestTest::RunTest(const FString& Parameters)
{
	using namespace AshinTwinStoreTest;
	FMemoryStorage Storage;
	FAshinTwinStore Store(Storage, TEXT("Slot"));
	TArray<uint8> Loaded;

	TestTrue(TEXT("nothing saved yet"), Store.Load(Loaded) == EAshinStoreResult::Empty);
	for (uint8 Value = 1; Value <= 5; ++Value)
	{
		TestTrue(TEXT("saved"), Store.Save(Payload(Value)));
		TestTrue(TEXT("loaded"), Store.Load(Loaded) == EAshinStoreResult::Loaded);
		TestTrue(TEXT("newest payload"), Loaded == Payload(Value));
	}
	TestEqual(TEXT("two files"), Storage.Files.Num(), 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinTwinStoreInterruptedTest, "Ashin.Save.InterruptedWriteKeepsPrevious", AshinTwinStoreTest::Flags)

bool FAshinTwinStoreInterruptedTest::RunTest(const FString& Parameters)
{
	using namespace AshinTwinStoreTest;
	FMemoryStorage Storage;
	FAshinTwinStore Store(Storage, TEXT("Slot"));
	TArray<uint8> Loaded;
	Store.Save(Payload(1));
	Store.Save(Payload(2));

	Storage.bInterruptWrites = true;
	TestFalse(TEXT("damage is noticed"), Store.Save(Payload(3)));
	TestFalse(TEXT("a retry hits the damaged copy, not the good one"), Store.Save(Payload(3)));
	TestTrue(TEXT("other copy used"), Store.Load(Loaded) == EAshinStoreResult::LoadedFromOtherCopy);
	TestTrue(TEXT("previous payload"), Loaded == Payload(2));

	Storage.bInterruptWrites = false;
	TestTrue(TEXT("saving works again"), Store.Save(Payload(4)));
	TestTrue(TEXT("both copies good"), Store.Load(Loaded) == EAshinStoreResult::Loaded);
	TestTrue(TEXT("new payload"), Loaded == Payload(4));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinTwinStoreDamageTest, "Ashin.Save.AnyDamagedByteIsDetected", AshinTwinStoreTest::Flags)

bool FAshinTwinStoreDamageTest::RunTest(const FString& Parameters)
{
	using namespace AshinTwinStoreTest;
	FMemoryStorage Good;
	FAshinTwinStore(Good, TEXT("Slot")).Save(Payload(1));
	FAshinTwinStore(Good, TEXT("Slot")).Save(Payload(2));

	// Find the newest file: without it the older payload is loaded.
	FString Newest;
	for (const TPair<FString, TArray<uint8>>& File : Good.Files)
	{
		FMemoryStorage Without = Good;
		Without.Files.Remove(File.Key);
		TArray<uint8> Loaded;
		FAshinTwinStore(Without, TEXT("Slot")).Load(Loaded);
		if (Loaded == Payload(1))
		{
			Newest = File.Key;
		}
	}

	for (int32 Index = 0; Index < Good.Files[Newest].Num(); ++Index)
	{
		FMemoryStorage Damaged = Good;
		Damaged.Files[Newest][Index] ^= 0x10;
		TArray<uint8> Loaded;
		TestTrue(TEXT("flipped byte"), FAshinTwinStore(Damaged, TEXT("Slot")).Load(Loaded) == EAshinStoreResult::LoadedFromOtherCopy);
		TestTrue(TEXT("older payload"), Loaded == Payload(1));

		Damaged = Good;
		Damaged.Files[Newest].SetNum(Index);
		TestTrue(TEXT("cut file"), FAshinTwinStore(Damaged, TEXT("Slot")).Load(Loaded) == EAshinStoreResult::LoadedFromOtherCopy);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinTwinStoreUnreadableTest, "Ashin.Save.UnreadableRecordIsNotOverwritten", AshinTwinStoreTest::Flags)

bool FAshinTwinStoreUnreadableTest::RunTest(const FString& Parameters)
{
	using namespace AshinTwinStoreTest;
	FMemoryStorage Storage;
	Storage.Files.Add(TEXT("Slot_A"), Payload(1));
	FAshinTwinStore Store(Storage, TEXT("Slot"));
	TArray<uint8> Loaded;

	TestTrue(TEXT("not mistaken for an empty slot"), Store.Load(Loaded) == EAshinStoreResult::Unreadable);
	TestFalse(TEXT("save refused"), Store.Save(Payload(2)));
	TestTrue(TEXT("file untouched"), Storage.Files[TEXT("Slot_A")] == Payload(1));

	TestTrue(TEXT("the player may delete it"), Store.Delete());
	TestTrue(TEXT("slot is free"), Store.Save(Payload(2)));
	return true;
}

#endif
