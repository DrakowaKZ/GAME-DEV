#include "Audio/AshinSoundBank.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace AshinSoundBankTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

	// Also proves that Config/Tags/Act1Audio.ini was loaded: an unknown tag would be invalid.
	FGameplayTag Tag(const TCHAR* Name)
	{
		return FGameplayTag::RequestGameplayTag(FName(Name), /*ErrorIfNotFound=*/false);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinSoundBankPickTest, "Ashin.Audio.TakeIsInRangeAndNotRepeated", AshinSoundBankTest::Flags)

bool FAshinSoundBankPickTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("no takes"), UAshinSoundBank::PickTake(0, INDEX_NONE, 0.5f), static_cast<int32>(INDEX_NONE));
	TestEqual(TEXT("a single take repeats"), UAshinSoundBank::PickTake(1, 0, 0.5f), 0);
	TestEqual(TEXT("upper bound stays in range"), UAshinSoundBank::PickTake(3, INDEX_NONE, 1.f), 2);

	for (int32 Last = 0; Last < 3; ++Last)
	{
		for (const float Random : { 0.f, 0.49f, 0.5f, 1.f })
		{
			const int32 Take = UAshinSoundBank::PickTake(3, Last, Random);
			TestTrue(TEXT("take in range"), Take >= 0 && Take < 3);
			TestNotEqual(TEXT("take differs from the last one"), Take, Last);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinSoundBankFindTest, "Ashin.Audio.EventIsFoundByExactTag", AshinSoundBankTest::Flags)

bool FAshinSoundBankFindTest::RunTest(const FString& Parameters)
{
	UAshinSoundBank* Bank = NewObject<UAshinSoundBank>();
	Bank->Events.AddDefaulted_GetRef().Event = AshinSoundBankTest::Tag(TEXT("audio.ashin.jump"));

	TestNotNull(TEXT("known event"), Bank->FindEvent(AshinSoundBankTest::Tag(TEXT("audio.ashin.jump"))));
	TestNull(TEXT("parent tag is not an event"), Bank->FindEvent(AshinSoundBankTest::Tag(TEXT("audio.ashin"))));
	TestNull(TEXT("empty tag"), Bank->FindEvent(FGameplayTag()));
	return true;
}

#endif
