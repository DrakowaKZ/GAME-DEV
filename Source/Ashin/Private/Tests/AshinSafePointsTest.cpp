#include "Misc/AutomationTest.h"
#include "World/AshinSafePoints.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace AshinSafePointsTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

	FGameplayTag Tag(const TCHAR* Name)
	{
		return FGameplayTag::RequestGameplayTag(FName(Name), /*ErrorIfNotFound=*/false);
	}

	FAshinSafePoint Point(const TCHAR* Name, int32 Order)
	{
		FAshinSafePoint Result;
		Result.Id = Tag(Name);
		Result.Order = Order;
		return Result;
	}

	FAshinSafePoints TwoPoints()
	{
		FAshinSafePoints Points;
		Points.Register(Point(TEXT("act1.cp1"), 1));
		Points.Register(Point(TEXT("act1.cp2"), 2));
		return Points;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinSafePointsForwardTest, "Ashin.World.SafePoints.WalkingBackKeepsCheckpoint", AshinSafePointsTest::Flags)

bool FAshinSafePointsForwardTest::RunTest(const FString& Parameters)
{
	const FAshinSafePoints Points = AshinSafePointsTest::TwoPoints();
	const FGameplayTag First = AshinSafePointsTest::Tag(TEXT("act1.cp1"));
	const FGameplayTag Second = AshinSafePointsTest::Tag(TEXT("act1.cp2"));

	TestTrue(TEXT("forward is accepted"), Points.IsForward(First, Second));
	TestFalse(TEXT("backward is refused"), Points.IsForward(Second, First));
	TestFalse(TEXT("the same point is refused"), Points.IsForward(First, First));
	TestTrue(TEXT("the first point is accepted from a clean slot"), Points.IsForward(FGameplayTag(), First));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinSafePointsUnknownTest, "Ashin.World.SafePoints.UnknownPointIsRefused", AshinSafePointsTest::Flags)

bool FAshinSafePointsUnknownTest::RunTest(const FString& Parameters)
{
	const FAshinSafePoints Points = AshinSafePointsTest::TwoPoints();
	const FGameplayTag Missing = AshinSafePointsTest::Tag(TEXT("act1.cp3"));

	TestFalse(TEXT("a point outside the level is refused"), Points.IsForward(AshinSafePointsTest::Tag(TEXT("act1.cp1")), Missing));
	TestNull(TEXT("it has no transform"), Points.Find(Missing));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinSafePointsDuplicateTest, "Ashin.World.SafePoints.DuplicateTagIsRefused", AshinSafePointsTest::Flags)

bool FAshinSafePointsDuplicateTest::RunTest(const FString& Parameters)
{
	FAshinSafePoints Points = AshinSafePointsTest::TwoPoints();

	TestFalse(TEXT("a repeated tag is refused"), Points.Register(AshinSafePointsTest::Point(TEXT("act1.cp1"), 5)));
	TestFalse(TEXT("an empty tag is refused"), Points.Register(FAshinSafePoint()));

	Points.Unregister(AshinSafePointsTest::Tag(TEXT("act1.cp1")));
	TestTrue(TEXT("a freed tag can be used again"), Points.Register(AshinSafePointsTest::Point(TEXT("act1.cp1"), 1)));
	return true;
}

#endif
