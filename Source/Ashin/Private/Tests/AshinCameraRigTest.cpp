#include "Misc/AutomationTest.h"
#include "Player/AshinCameraRig.h"
#include "Player/AshinMovementSettings.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace AshinCameraRigTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;
	constexpr float Frame = 1.f / 60.f;
	constexpr float Wide = 16.f / 9.f;
	constexpr float HeroHeight = 176.f;

	FVector Run(FAshinCameraRig& Rig, float Seconds, const FVector& Feet, int32 Facing, bool bGrounded)
	{
		const FAshinCameraSettings Settings;
		for (float Time = 0.f; Time < Seconds; Time += Frame)
		{
			Rig.Tick(Frame, Feet, Facing, bGrounded, Settings);
		}
		return Rig.GetCenter();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinCameraNextLedgeTest, "Ashin.Camera.NextLedgeIsVisibleBeforeTakeOff", AshinCameraRigTest::Flags)

bool FAshinCameraNextLedgeTest::RunTest(const FString& Parameters)
{
	const FAshinCameraSettings Settings;
	for (const int32 Facing : { 1, -1 })
	{
		FAshinCameraRig Rig;
		Rig.Snap(FVector::ZeroVector, -Facing, Settings);
		AshinCameraRigTest::Run(Rig, 1.f, FVector::ZeroVector, Facing, true);
		// The widest running gap plus 150 cm of the platform behind it, level and at the highest free jump.
		TestTrue(TEXT("level landing"), Rig.IsInView(FVector(Facing * 480.f, 0.f, 0.f), 0.f, AshinCameraRigTest::Wide, Settings));
		TestTrue(TEXT("higher landing"), Rig.IsInView(FVector(Facing * 480.f, 0.f, 150.f), 0.f, AshinCameraRigTest::Wide, Settings));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinCameraTurnTest, "Ashin.Camera.ShortTurnDoesNotShiftView", AshinCameraRigTest::Flags)

bool FAshinCameraTurnTest::RunTest(const FString& Parameters)
{
	const FAshinCameraSettings Settings;
	FAshinCameraRig Rig;
	Rig.Snap(FVector::ZeroVector, 1, Settings);
	TestTrue(TEXT("a 0.2 s glance back keeps the view"), FMath::IsNearlyEqual(AshinCameraRigTest::Run(Rig, 0.2f, FVector::ZeroVector, -1, true).X, static_cast<double>(Settings.LeadDistance), 0.1));
	AshinCameraRigTest::Run(Rig, 0.1f, FVector::ZeroVector, 1, true);
	TestTrue(TEXT("a real turn shifts it to the other side"), FMath::IsNearlyEqual(AshinCameraRigTest::Run(Rig, 1.f, FVector::ZeroVector, -1, true).X, static_cast<double>(-Settings.LeadDistance), 0.1));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinCameraJumpTest, "Ashin.Camera.JumpDoesNotMoveViewUp", AshinCameraRigTest::Flags)

bool FAshinCameraJumpTest::RunTest(const FString& Parameters)
{
	const FAshinCameraSettings Settings;
	const float JumpHeight = FAshinMovementSettings().JumpHeight;
	FAshinCameraRig Rig;
	Rig.Snap(FVector::ZeroVector, 1, Settings);
	const FVector Apex(0.f, 0.f, JumpHeight);
	TestTrue(TEXT("height is unchanged"), FMath::IsNearlyEqual(AshinCameraRigTest::Run(Rig, 0.4f, Apex, 1, false).Z, static_cast<double>(Settings.CenterHeight), 0.1));
	TestTrue(TEXT("the head stays in the frame"),
		Rig.IsInView(Apex + FVector(0.f, 0.f, AshinCameraRigTest::HeroHeight), 0.f, AshinCameraRigTest::Wide, Settings));
	TestTrue(TEXT("landing higher moves the view up"), FMath::IsNearlyEqual(AshinCameraRigTest::Run(Rig, 2.f, Apex, 1, true).Z, static_cast<double>(JumpHeight + Settings.CenterHeight), 0.1));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinCameraFallTest, "Ashin.Camera.LongFallKeepsHeroInFrame", AshinCameraRigTest::Flags)

bool FAshinCameraFallTest::RunTest(const FString& Parameters)
{
	const FAshinCameraSettings Settings;
	FAshinCameraRig Rig;
	Rig.Snap(FVector::ZeroVector, 1, Settings);
	bool bAlwaysVisible = true;
	FVector Feet = FVector::ZeroVector;
	for (int32 Index = 0; Index < 60; ++Index)
	{
		Feet.Z -= 2500.f * AshinCameraRigTest::Frame;
		Rig.Tick(AshinCameraRigTest::Frame, Feet, 1, false, Settings);
		bAlwaysVisible &= Rig.IsInView(Feet, 0.f, AshinCameraRigTest::Wide, Settings);
	}
	TestTrue(TEXT("the feet never leave the frame"), bAlwaysVisible);
	return true;
}

#endif
