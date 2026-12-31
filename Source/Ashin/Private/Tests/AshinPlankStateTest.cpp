#include "Misc/AutomationTest.h"
#include "World/AshinPlankState.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace AshinPlankStateTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinPlankTakeFirstTest, "Ashin.World.Plank.MustBeTakenBeforePlacing", AshinPlankStateTest::Flags)

bool FAshinPlankTakeFirstTest::RunTest(const FString& Parameters)
{
	FAshinPlankState State;
	TestFalse(TEXT("a stored section cannot be placed"), State.PlaceAt(EAshinPlankPlace::Correct));
	TestTrue(TEXT("it can be taken"), State.Take());
	TestFalse(TEXT("but only once"), State.Take());
	TestTrue(TEXT("then it can be placed"), State.PlaceAt(EAshinPlankPlace::Correct));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinPlankWrongTest, "Ashin.World.Plank.WrongPlaceCanBeChanged", AshinPlankStateTest::Flags)

bool FAshinPlankWrongTest::RunTest(const FString& Parameters)
{
	FAshinPlankState State;
	State.Take();
	TestTrue(TEXT("the wrong place is allowed"), State.PlaceAt(EAshinPlankPlace::Wrong));
	TestFalse(TEXT("placing it there again does nothing"), State.CanPlaceAt(EAshinPlankPlace::Wrong));
	TestTrue(TEXT("the other slot calls it over"), State.PlaceAt(EAshinPlankPlace::Correct));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinPlankFinalTest, "Ashin.World.Plank.CorrectPlaceIsFinalAndRestored", AshinPlankStateTest::Flags)

bool FAshinPlankFinalTest::RunTest(const FString& Parameters)
{
	FAshinPlankState State;
	State.Restore(/*bSolved=*/true);
	TestTrue(TEXT("a solved crossing is restored"), State.GetPlace() == EAshinPlankPlace::Correct);
	TestFalse(TEXT("and the section cannot be moved away"), State.CanPlaceAt(EAshinPlankPlace::Wrong));
	TestFalse(TEXT("or taken"), State.Take());

	State.Restore(/*bSolved=*/false);
	TestTrue(TEXT("a new attempt starts from the shore"), State.GetPlace() == EAshinPlankPlace::Stored);
	return true;
}

#endif
