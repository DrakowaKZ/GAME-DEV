#include "Misc/AutomationTest.h"
#include "Player/AshinLedgeLogic.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace AshinLedgeTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;
	constexpr float Radius = 30.f;

	/** Corner at the origin, the hero in the air before it, Height cm below and Gap cm away. */
	bool CanGrab(int32 Direction, float Gap, float Height, int32 Facing, float VerticalSpeed)
	{
		FAshinLedgeEdge Edge;
		Edge.Direction = Direction;
		const FVector Feet(-Direction * (Gap + Radius), 0.f, -Height);
		return FAshinLedgeLogic::CanGrab(Edge, Feet, Radius, Facing, VerticalSpeed, FAshinMovementSettings());
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinLedgeGrabTest, "Ashin.Ledge.GrabNeedsReachHeightAndFacing", AshinLedgeTest::Flags)

bool FAshinLedgeGrabTest::RunTest(const FString& Parameters)
{
	for (const int32 Direction : { 1, -1 })
	{
		TestTrue(TEXT("in reach while falling"), AshinLedgeTest::CanGrab(Direction, 20.f, 150.f, Direction, -300.f));
		TestFalse(TEXT("too far"), AshinLedgeTest::CanGrab(Direction, 60.f, 150.f, Direction, -300.f));
		TestFalse(TEXT("too high"), AshinLedgeTest::CanGrab(Direction, 20.f, 210.f, Direction, -300.f));
		TestFalse(TEXT("too low"), AshinLedgeTest::CanGrab(Direction, 20.f, 80.f, Direction, -300.f));
		TestFalse(TEXT("looking away"), AshinLedgeTest::CanGrab(Direction, 20.f, 150.f, -Direction, -300.f));
		TestFalse(TEXT("still rising fast"), AshinLedgeTest::CanGrab(Direction, 20.f, 150.f, Direction, 600.f));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinLedgeMetricsTest, "Ashin.Ledge.LevelHeightsAreReachable", AshinLedgeTest::Flags)

bool FAshinLedgeMetricsTest::RunTest(const FString& Parameters)
{
	const FAshinMovementSettings Settings;
	// Levels place climbs 200-320 cm above the ground. At the top of the jump the speed is zero.
	TestTrue(TEXT("320 cm from the top of a held jump"), AshinLedgeTest::CanGrab(1, 0.f, 320.f - Settings.JumpHeight, 1, 0.f));
	TestTrue(TEXT("200 cm on the way down"), AshinLedgeTest::CanGrab(1, 0.f, 200.f - 60.f, 1, -300.f));
	// The window must be taller than one frame of the fastest fall in a level at 30 fps.
	TestTrue(TEXT("a fast fall cannot skip the window"), Settings.LedgeMaxHeight - Settings.LedgeMinHeight > 2000.f / 30.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinLedgeClimbTest, "Ashin.Ledge.PullUpEndsOnThePlatform", AshinLedgeTest::Flags)

bool FAshinLedgeClimbTest::RunTest(const FString& Parameters)
{
	const FAshinMovementSettings Settings;
	for (const int32 Direction : { 1, -1 })
	{
		FAshinLedgeEdge Edge;
		Edge.Corner = FVector(1000.f, 0.f, 300.f);
		Edge.Direction = Direction;

		bool bInsideWall = false;
		for (int32 Step = 0; Step <= 20; ++Step)
		{
			const FVector Feet = FAshinLedgeLogic::GetClimbFeet(Edge, AshinLedgeTest::Radius, Step / 20.f, Settings);
			const float FrontPastEdge = (Feet.X - Edge.Corner.X) * Direction + AshinLedgeTest::Radius;
			bInsideWall |= FrontPastEdge > 0.f && Feet.Z < Edge.Corner.Z;
		}
		TestFalse(TEXT("the hero never enters the platform"), bInsideWall);

		const FVector End = FAshinLedgeLogic::GetClimbFeet(Edge, AshinLedgeTest::Radius, 1.f, Settings);
		TestTrue(TEXT("the whole capsule is over the platform"), (End.X - Edge.Corner.X) * Direction >= AshinLedgeTest::Radius);
		TestTrue(TEXT("the feet are just above it"), End.Z > Edge.Corner.Z && End.Z < Edge.Corner.Z + 5.f);
	}
	return true;
}

#endif
