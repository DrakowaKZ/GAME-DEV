#include "Core/Progress/AshinChapterProgress.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace AshinProgressTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

	// Also proves that Config/Tags/Act1.ini was loaded: an unknown tag would be invalid.
	FGameplayTag Tag(const TCHAR* Name)
	{
		return FGameplayTag::RequestGameplayTag(FName(Name), /*ErrorIfNotFound=*/false);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinProgressRepeatedFactTest, "Ashin.Progress.RepeatedFactIsRecordedOnce", AshinProgressTest::Flags)

bool FAshinProgressRepeatedFactTest::RunTest(const FString& Parameters)
{
	const FGameplayTag Staff = AshinProgressTest::Tag(TEXT("act1.item.staff"));
	FAshinChapterProgress Progress;

	TestTrue(TEXT("first event is new"), Progress.AddFact(Staff));
	TestFalse(TEXT("repeated event is ignored"), Progress.AddFact(Staff));
	TestEqual(TEXT("one fact stored"), Progress.Facts.Num(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinProgressParentTagTest, "Ashin.Progress.ParentTagIsNotAFact", AshinProgressTest::Flags)

bool FAshinProgressParentTagTest::RunTest(const FString& Parameters)
{
	FAshinChapterProgress Progress;
	Progress.AddFact(AshinProgressTest::Tag(TEXT("act1.item.staff")));

	TestFalse(TEXT("act1.item was never recorded"), Progress.HasFact(AshinProgressTest::Tag(TEXT("act1.item"))));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinProgressCheckpointTest, "Ashin.Progress.InvalidCheckpointKeepsPrevious", AshinProgressTest::Flags)

bool FAshinProgressCheckpointTest::RunTest(const FString& Parameters)
{
	const FGameplayTag Second = AshinProgressTest::Tag(TEXT("act1.cp2"));
	FAshinChapterProgress Progress;

	TestTrue(TEXT("checkpoint accepted"), Progress.SetCheckpoint(Second));
	TestFalse(TEXT("empty tag rejected"), Progress.SetCheckpoint(FGameplayTag()));
	TestTrue(TEXT("previous checkpoint kept"), Progress.Checkpoint == Second);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinProgressSceneTest, "Ashin.Progress.NewSceneForgetsSafePlace", AshinProgressTest::Flags)

bool FAshinProgressSceneTest::RunTest(const FString& Parameters)
{
	FAshinChapterProgress Progress;
	TestTrue(TEXT("first scene"), Progress.EnterScene(AshinProgressTest::Tag(TEXT("act1.scene02"))));
	Progress.SetSafeLocation(FVector(100.0, 0.0, 0.0));

	TestFalse(TEXT("same scene changes nothing"), Progress.EnterScene(AshinProgressTest::Tag(TEXT("act1.scene02"))));
	TestTrue(TEXT("safe place kept"), Progress.bHasSafeLocation);
	TestTrue(TEXT("next scene"), Progress.EnterScene(AshinProgressTest::Tag(TEXT("act1.scene03"))));
	TestFalse(TEXT("old safe place dropped"), Progress.bHasSafeLocation);
	return true;
}

#endif
