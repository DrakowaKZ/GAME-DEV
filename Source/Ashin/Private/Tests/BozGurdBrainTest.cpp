#include "Companion/BozGurdBrain.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace BozGurdBrainTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;
	constexpr float Frame = 0.05f;
	constexpr float HeroWalk = 220.f;
	constexpr float HeroRun = 520.f;

	// Round numbers of its own, so tuning the game does not break the tests.
	FBozGurdTuning MakeTuning()
	{
		FBozGurdTuning Result;
		Result.MinLead = 200.f;
		Result.MaxLead = 400.f;
		Result.LagDistance = 500.f;
		Result.WalkSpeed = 250.f;
		Result.RunSpeed = 600.f;
		Result.HeroIdleSpeed = 10.f;
		Result.SignalRange = 800.f;
		Result.SignalDuration = 1.f;
		Result.RepeatDelay = 6.f;
		Result.AssistRepeatDelay = 3.f;
		return Result;
	}

	FBozGurdBrain MakeBrain(const TArray<float>& Stops, float RouteLength = 3000.f)
	{
		FBozGurdBrain Result;
		Result.Reset(MakeTuning(), Stops, RouteLength);
		return Result;
	}

	/** Runs the wolf with Ashin held at one place. HeroSpeed only tells the wolf whether he stands still. */
	void Run(FBozGurdBrain& Brain, float Seconds, float HeroDistance, float HeroSpeed = 0.f, bool bAssist = false)
	{
		FBozGurdInput Input;
		Input.HeroDistance = HeroDistance;
		Input.HeroSpeed = HeroSpeed;
		Input.bAssistMode = bAssist;
		Input.DeltaSeconds = Frame;
		for (int32 Step = FMath::RoundToInt(Seconds / Frame); Step > 0; --Step)
		{
			Brain.Advance(Input);
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBozGurdWalksAheadTest, "Ashin.BozGurd.WalksTowardTheNextStop", BozGurdBrainTest::Flags)

bool FBozGurdWalksAheadTest::RunTest(const FString& Parameters)
{
	FBozGurdBrain Brain = BozGurdBrainTest::MakeBrain({1000.f});
	BozGurdBrainTest::Run(Brain, 1.f, 0.f, BozGurdBrainTest::HeroWalk);

	TestTrue(TEXT("leads"), Brain.GetState() == EBozGurdState::Lead);
	TestEqual(TEXT("one second of walking"), Brain.GetDistance(), 250.f, 0.1f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBozGurdPointsAtStopTest, "Ashin.BozGurd.PointsOnReachingAStop", BozGurdBrainTest::Flags)

bool FBozGurdPointsAtStopTest::RunTest(const FString& Parameters)
{
	FBozGurdBrain Brain = BozGurdBrainTest::MakeBrain({240.f});
	BozGurdBrainTest::Run(Brain, 1.f, 0.f);

	TestTrue(TEXT("points"), Brain.GetState() == EBozGurdState::Point);
	TestEqual(TEXT("stands exactly at the stop"), Brain.GetDistance(), 240.f, 0.01f);
	TestEqual(TEXT("points at the first stop"), Brain.GetNextStop(), 0);
	TestEqual(TEXT("does not move"), Brain.GetSpeed(), 0.f, 0.01f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBozGurdWaitsAfterSignalTest, "Ashin.BozGurd.WaitsForDistantAshinAfterTheSignal", BozGurdBrainTest::Flags)

bool FBozGurdWaitsAfterSignalTest::RunTest(const FString& Parameters)
{
	FBozGurdBrain Brain = BozGurdBrainTest::MakeBrain({240.f});
	BozGurdBrainTest::Run(Brain, 4.f, 0.f);

	TestTrue(TEXT("waits"), Brain.GetState() == EBozGurdState::Wait);
	TestEqual(TEXT("stays at the stop"), Brain.GetDistance(), 240.f, 0.01f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBozGurdMovesOnTest, "Ashin.BozGurd.LeadsToTheNextStopWhenAshinComesClose", BozGurdBrainTest::Flags)

bool FBozGurdMovesOnTest::RunTest(const FString& Parameters)
{
	FBozGurdBrain Brain = BozGurdBrainTest::MakeBrain({240.f, 2000.f});
	BozGurdBrainTest::Run(Brain, 4.f, 0.f);
	BozGurdBrainTest::Run(Brain, 0.5f, 100.f, BozGurdBrainTest::HeroWalk);

	TestTrue(TEXT("leads again"), Brain.GetState() == EBozGurdState::Lead);
	TestEqual(TEXT("to the second stop"), Brain.GetNextStop(), 1);
	TestTrue(TEXT("left the first stop"), Brain.GetDistance() > 240.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBozGurdLaggingHeroTest, "Ashin.BozGurd.StopsWhenAshinLagsBehind", BozGurdBrainTest::Flags)

bool FBozGurdLaggingHeroTest::RunTest(const FString& Parameters)
{
	FBozGurdBrain Brain = BozGurdBrainTest::MakeBrain({2000.f});
	BozGurdBrainTest::Run(Brain, 5.f, 0.f, BozGurdBrainTest::HeroWalk);
	TestTrue(TEXT("waits"), Brain.GetState() == EBozGurdState::Wait);
	TestTrue(TEXT("no further than one frame past the limit"), Brain.GetDistance() <= 500.f + 250.f * BozGurdBrainTest::Frame);

	BozGurdBrainTest::Run(Brain, 0.5f, 50.f, BozGurdBrainTest::HeroWalk);
	TestTrue(TEXT("still waits inside the dead zone"), Brain.GetState() == EBozGurdState::Wait);

	BozGurdBrainTest::Run(Brain, 0.1f, 150.f, BozGurdBrainTest::HeroWalk);
	TestTrue(TEXT("leads once Ashin is near"), Brain.GetState() == EBozGurdState::Lead);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBozGurdRepeatsSignalTest, "Ashin.BozGurd.RepeatsTheSignalWhenAshinStandsStill", BozGurdBrainTest::Flags)

bool FBozGurdRepeatsSignalTest::RunTest(const FString& Parameters)
{
	// Reaches the stop at 0.95 s and ends the first signal about a second later.
	FBozGurdBrain Brain = BozGurdBrainTest::MakeBrain({240.f});
	BozGurdBrainTest::Run(Brain, 6.5f, 0.f);
	TestTrue(TEXT("delay counts from the end of the signal"), Brain.GetState() == EBozGurdState::Wait);

	BozGurdBrainTest::Run(Brain, 2.f, 0.f);
	TestTrue(TEXT("repeated after the delay"), Brain.GetState() == EBozGurdState::Point);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBozGurdMovingHeroTest, "Ashin.BozGurd.DoesNotRepeatTheSignalWhileAshinMoves", BozGurdBrainTest::Flags)

bool FBozGurdMovingHeroTest::RunTest(const FString& Parameters)
{
	FBozGurdBrain Brain = BozGurdBrainTest::MakeBrain({240.f});
	BozGurdBrainTest::Run(Brain, 8.5f, 0.f, BozGurdBrainTest::HeroWalk);

	TestTrue(TEXT("waits quietly"), Brain.GetState() == EBozGurdState::Wait);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBozGurdAssistModeTest, "Ashin.BozGurd.RepeatsTheSignalSoonerInAssistMode", BozGurdBrainTest::Flags)

bool FBozGurdAssistModeTest::RunTest(const FString& Parameters)
{
	FBozGurdBrain Brain = BozGurdBrainTest::MakeBrain({240.f});
	BozGurdBrainTest::Run(Brain, 5.5f, 0.f, 0.f, /*bAssist=*/true);

	TestTrue(TEXT("already repeated"), Brain.GetState() == EBozGurdState::Point);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBozGurdOvertakenTest, "Ashin.BozGurd.DropsTheSignalAndRunsWhenOvertaken", BozGurdBrainTest::Flags)

bool FBozGurdOvertakenTest::RunTest(const FString& Parameters)
{
	FBozGurdBrain Brain = BozGurdBrainTest::MakeBrain({240.f, 700.f, 2000.f});
	BozGurdBrainTest::Run(Brain, 1.f, 0.f);
	TestTrue(TEXT("pointing before he passes"), Brain.GetState() == EBozGurdState::Point);

	BozGurdBrainTest::Run(Brain, 0.1f, 900.f);
	TestTrue(TEXT("leads"), Brain.GetState() == EBozGurdState::Lead);
	TestEqual(TEXT("skips both passed stops"), Brain.GetNextStop(), 2);
	TestEqual(TEXT("runs"), Brain.GetSpeed(), 600.f, 0.01f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBozGurdRegainsLeadTest, "Ashin.BozGurd.RunsUntilItIsAheadAgain", BozGurdBrainTest::Flags)

bool FBozGurdRegainsLeadTest::RunTest(const FString& Parameters)
{
	FBozGurdBrain Brain = BozGurdBrainTest::MakeBrain({2500.f});
	BozGurdBrainTest::Run(Brain, 1.75f, 900.f);
	TestTrue(TEXT("already past Ashin"), Brain.GetDistance() > 900.f);
	TestEqual(TEXT("keeps running to clear him"), Brain.GetSpeed(), 600.f, 0.01f);

	BozGurdBrainTest::Run(Brain, 0.25f, 900.f);
	TestEqual(TEXT("walks once the lead is back"), Brain.GetSpeed(), 250.f, 0.01f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBozGurdRunningHeroTest, "Ashin.BozGurd.RunsWithARunningAshin", BozGurdBrainTest::Flags)

bool FBozGurdRunningHeroTest::RunTest(const FString& Parameters)
{
	FBozGurdBrain Brain = BozGurdBrainTest::MakeBrain({2000.f});
	BozGurdBrainTest::Run(Brain, 0.1f, 0.f, BozGurdBrainTest::HeroRun);

	TestEqual(TEXT("runs"), Brain.GetSpeed(), 600.f, 0.01f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBozGurdRouteEndTest, "Ashin.BozGurd.WaitsSilentlyAtTheEndOfTheRoute", BozGurdBrainTest::Flags)

bool FBozGurdRouteEndTest::RunTest(const FString& Parameters)
{
	FBozGurdBrain Brain = BozGurdBrainTest::MakeBrain({240.f}, 1000.f);
	BozGurdBrainTest::Run(Brain, 30.f, 1500.f);

	TestTrue(TEXT("waits, although Ashin stood still for long"), Brain.GetState() == EBozGurdState::Wait);
	BozGurdBrainTest::Run(Brain, BozGurdBrainTest::Frame, 1500.f);
	TestTrue(TEXT("does not flicker between states"), Brain.GetState() == EBozGurdState::Wait);
	TestEqual(TEXT("stays on the route"), Brain.GetDistance(), 1000.f, 0.01f);
	TestTrue(TEXT("nothing left to point at"), Brain.GetNextStop() == INDEX_NONE);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBozGurdFarHeroTest, "Ashin.BozGurd.SavesTheSignalUntilAshinIsInRange", BozGurdBrainTest::Flags)

bool FBozGurdFarHeroTest::RunTest(const FString& Parameters)
{
	// The wolf starts on its first stop, Ashin is still far before the route.
	FBozGurdBrain Brain = BozGurdBrainTest::MakeBrain({0.f, 2000.f});
	BozGurdBrainTest::Run(Brain, 6.5f, -5000.f);
	TestTrue(TEXT("silent, although Ashin stands still"), Brain.GetState() == EBozGurdState::Wait);
	TestEqual(TEXT("has not left without him"), Brain.GetDistance(), 0.f, 0.01f);

	BozGurdBrainTest::Run(Brain, 0.1f, -700.f, BozGurdBrainTest::HeroWalk);
	TestTrue(TEXT("points once he is in range"), Brain.GetState() == EBozGurdState::Point);
	TestEqual(TEXT("at the first stop"), Brain.GetNextStop(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBozGurdLeftBehindTest, "Ashin.BozGurd.DoesNotRepeatTheSignalForADistantAshin", BozGurdBrainTest::Flags)

bool FBozGurdLeftBehindTest::RunTest(const FString& Parameters)
{
	FBozGurdBrain Brain = BozGurdBrainTest::MakeBrain({240.f});
	BozGurdBrainTest::Run(Brain, 4.f, 0.f);
	BozGurdBrainTest::Run(Brain, 4.5f, -1000.f);

	TestTrue(TEXT("waits quietly"), Brain.GetState() == EBozGurdState::Wait);
	return true;
}

#endif
