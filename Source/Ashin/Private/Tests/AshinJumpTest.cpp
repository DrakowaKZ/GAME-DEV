#include "Misc/AutomationTest.h"
#include "Player/AshinJumpLogic.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace AshinJumpTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;
	constexpr float Frame = 1.f / 60.f;

	struct FFlight
	{
		float Height = 0.f;
		float Duration = 0.f;
	};

	/** One jump from flat ground, moved the way UCharacterMovementComponent moves a falling character. */
	FFlight Fly(float HoldTime, float FrameTime, const FAshinJumpAssist& Assist)
	{
		const FAshinMovementSettings Settings;
		FAshinJumpLogic Logic;
		FFlight Flight;
		float Z = 0.f;
		float Speed = 0.f;
		bool bGrounded = true;

		Logic.Press();
		do
		{
			if (Flight.Duration >= HoldTime)
			{
				Logic.Release();
			}
			const FAshinJumpCommand Command = Logic.Tick(FrameTime, bGrounded, Settings, Assist);
			if (Command.bStartJump)
			{
				Speed = Settings.GetJumpSpeed();
				bGrounded = false;
			}
			if (Command.bCutRise)
			{
				Speed = FMath::Min(Speed, Settings.JumpCutSpeed);
			}
			const float Gravity = Settings.GetRiseGravity() * (Speed <= 0.f ? Settings.FallGravityMultiplier : 1.f);
			const float NextSpeed = Speed - Gravity * FrameTime;
			Z += (Speed + NextSpeed) * 0.5f * FrameTime;
			Speed = NextSpeed;
			Flight.Height = FMath::Max(Flight.Height, Z);
			Flight.Duration += FrameTime;
		}
		while (Z > 0.f && Flight.Duration < 5.f);
		return Flight;
	}

	/** Presses in the air and lands FramesBefore frames later. */
	bool JumpsAfterEarlyPress(int32 FramesBefore, const FAshinJumpAssist& Assist)
	{
		const FAshinMovementSettings Settings;
		FAshinJumpLogic Logic;
		Logic.Press();
		for (int32 Index = 0; Index < FramesBefore; ++Index)
		{
			Logic.Tick(Frame, false, Settings, Assist);
		}
		return Logic.Tick(Frame, true, Settings, Assist).bStartJump;
	}

	/** Walks off a ledge and presses on the given frame in the air, counted from 1. */
	bool JumpsAfterLedge(int32 AirFrame, const FAshinJumpAssist& Assist)
	{
		const FAshinMovementSettings Settings;
		FAshinJumpLogic Logic;
		Logic.Tick(Frame, true, Settings, Assist);
		for (int32 Index = 1; Index < AirFrame; ++Index)
		{
			Logic.Tick(Frame, false, Settings, Assist);
		}
		Logic.Press();
		return Logic.Tick(Frame, false, Settings, Assist).bStartJump;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinJumpHeightTest, "Ashin.Jump.PressLengthSetsHeight", AshinJumpTest::Flags)

bool FAshinJumpHeightTest::RunTest(const FString& Parameters)
{
	const FAshinJumpAssist Standard;
	for (const float FramesPerSecond : { 30.f, 60.f, 120.f })
	{
		const float FrameTime = 1.f / FramesPerSecond;
		const float Held = AshinJumpTest::Fly(1.f, FrameTime, Standard).Height;
		const float Tapped = AshinJumpTest::Fly(0.f, FrameTime, Standard).Height;
		TestTrue(FString::Printf(TEXT("held jump is 180 cm at %.0f fps, got %.1f"), FramesPerSecond, Held), FMath::Abs(Held - 180.f) < 2.f);
		TestTrue(FString::Printf(TEXT("tap is 85-105 cm at %.0f fps, got %.1f"), FramesPerSecond, Tapped), Tapped > 85.f && Tapped < 105.f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinJumpAssistHeightTest, "Ashin.Jump.AssistTapGivesFullHeight", AshinJumpTest::Flags)

bool FAshinJumpAssistHeightTest::RunTest(const FString& Parameters)
{
	const float Height = AshinJumpTest::Fly(0.f, AshinJumpTest::Frame, GetDefault<UAshinMovementData>()->Assist).Height;
	TestTrue(TEXT("tap reaches 180 cm"), FMath::Abs(Height - 180.f) < 2.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinJumpDistanceTest, "Ashin.Jump.RunningJumpMatchesLevelMetrics", AshinJumpTest::Flags)

bool FAshinJumpDistanceTest::RunTest(const FString& Parameters)
{
	const FAshinMovementSettings Settings;
	const float Duration = AshinJumpTest::Fly(1.f, AshinJumpTest::Frame, FAshinJumpAssist()).Duration;
	const float Run = Duration * Settings.RunSpeed;
	const float Walk = Duration * Settings.WalkSpeed;
	TestTrue(FString::Printf(TEXT("running jump crosses 330 cm with a margin, got %.0f"), Run), Run > 330.f * 1.15f);
	TestTrue(FString::Printf(TEXT("walking jump crosses 140 cm with a margin, got %.0f"), Walk), Walk > 140.f * 1.15f);
	TestTrue(TEXT("a late assisted jump does not cross 600 cm"),
		Run + GetDefault<UAshinMovementData>()->Assist.CoyoteTime * Settings.RunSpeed < 600.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinJumpBufferTest, "Ashin.Jump.EarlyPressIsKept", AshinJumpTest::Flags)

bool FAshinJumpBufferTest::RunTest(const FString& Parameters)
{
	const FAshinJumpAssist Standard;
	const FAshinJumpAssist Assist = GetDefault<UAshinMovementData>()->Assist;
	TestTrue(TEXT("117 ms early jumps"), AshinJumpTest::JumpsAfterEarlyPress(7, Standard));
	TestFalse(TEXT("133 ms early does not"), AshinJumpTest::JumpsAfterEarlyPress(8, Standard));
	TestTrue(TEXT("200 ms early jumps in assist mode"), AshinJumpTest::JumpsAfterEarlyPress(12, Assist));
	TestFalse(TEXT("217 ms early does not"), AshinJumpTest::JumpsAfterEarlyPress(13, Assist));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinJumpCoyoteTest, "Ashin.Jump.LatePressAfterLedgeIsAccepted", AshinJumpTest::Flags)

bool FAshinJumpCoyoteTest::RunTest(const FString& Parameters)
{
	const FAshinJumpAssist Standard;
	TestTrue(TEXT("100 ms late jumps"), AshinJumpTest::JumpsAfterLedge(6, Standard));
	TestFalse(TEXT("117 ms late does not"), AshinJumpTest::JumpsAfterLedge(7, Standard));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinJumpSinglePressTest, "Ashin.Jump.NoSecondJumpInTheAir", AshinJumpTest::Flags)

bool FAshinJumpSinglePressTest::RunTest(const FString& Parameters)
{
	const FAshinMovementSettings Settings;
	const FAshinJumpAssist Standard;
	FAshinJumpLogic Logic;
	Logic.Press();
	TestTrue(TEXT("jumps from the ground"), Logic.Tick(AshinJumpTest::Frame, true, Settings, Standard).bStartJump);
	Logic.Release();
	Logic.Press();
	TestFalse(TEXT("a press right after take-off is not a late ledge jump"), Logic.Tick(AshinJumpTest::Frame, false, Settings, Standard).bStartJump);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinJumpResetTest, "Ashin.Jump.ResetForgetsPress", AshinJumpTest::Flags)

bool FAshinJumpResetTest::RunTest(const FString& Parameters)
{
	FAshinJumpLogic Logic;
	Logic.Press();
	Logic.Reset();
	TestFalse(TEXT("no jump"), Logic.Tick(AshinJumpTest::Frame, true, FAshinMovementSettings(), FAshinJumpAssist()).bStartJump);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinRunRampTest, "Ashin.Run.HoldingDirectionBuildsSpeed", AshinJumpTest::Flags)

bool FAshinRunRampTest::RunTest(const FString& Parameters)
{
	const FAshinMovementSettings Settings;
	FAshinRunRamp Ramp;
	const auto Hold = [&](int32 Frames, int32 Direction, bool bGrounded)
	{
		float Speed = 0.f;
		for (int32 Index = 0; Index < Frames; ++Index)
		{
			Speed = Ramp.Tick(AshinJumpTest::Frame, Direction, bGrounded, Settings);
		}
		return Speed;
	};

	TestEqual(TEXT("starts at walking speed"), Hold(1, 1, true), Settings.WalkSpeed);
	TestTrue(TEXT("half a second gives running speed"), FMath::IsNearlyEqual(Hold(31, 1, true), Settings.RunSpeed, 0.1f));
	TestTrue(TEXT("letting go in the air keeps it"), FMath::IsNearlyEqual(Hold(10, 0, false), Settings.RunSpeed, 0.1f));
	TestEqual(TEXT("turning starts over"), Hold(1, -1, true), Settings.WalkSpeed);
	Hold(31, -1, true);
	Hold(1, 0, true);
	TestEqual(TEXT("letting go on the ground starts over"), Hold(1, -1, true), Settings.WalkSpeed);
	return true;
}

#endif
