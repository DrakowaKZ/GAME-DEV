#include "Audio/AshinMotionSounds.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace AshinMotionSoundsTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;
	constexpr float Frame = 1.f / 60.f;

	FAshinMotion Ground(float Speed)
	{
		FAshinMotion Motion;
		Motion.Speed = Speed;
		return Motion;
	}

	FAshinMotion Air(float VerticalSpeed)
	{
		FAshinMotion Motion;
		Motion.bGrounded = false;
		Motion.VerticalSpeed = VerticalSpeed;
		return Motion;
	}

	/** Number of the given sounds in one second of steady movement. */
	int32 CountInSecond(FAshinMotionSounds& Sounds, const FAshinMotion& Motion, EAshinMotionSound Wanted)
	{
		int32 Count = 0;
		for (int32 Index = 0; Index < 60; ++Index)
		{
			Count += Sounds.Tick(Frame, Motion) == Wanted ? 1 : 0;
		}
		return Count;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinStepSoundTest, "Ashin.Audio.StepsFollowTheSpeed", AshinMotionSoundsTest::Flags)

bool FAshinStepSoundTest::RunTest(const FString& Parameters)
{
	using namespace AshinMotionSoundsTest;

	FAshinMotionSounds Standing;
	TestEqual(TEXT("no steps while standing"), CountInSecond(Standing, Ground(0.f), EAshinMotionSound::Step), 0);
	FAshinMotionSounds Walk;
	TestEqual(TEXT("220 cm/s, 75 cm a step"), CountInSecond(Walk, Ground(220.f), EAshinMotionSound::Step), 3);
	FAshinMotionSounds Run;
	TestEqual(TEXT("520 cm/s, 140 cm a step"), CountInSecond(Run, Ground(520.f), EAshinMotionSound::Step), 4);

	FAshinMotion Roll = Ground(790.f);
	Roll.bRolling = true;
	FAshinMotionSounds Rolling;
	TestEqual(TEXT("no steps in a roll"), CountInSecond(Rolling, Roll, EAshinMotionSound::Step), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinJumpSoundTest, "Ashin.Audio.JumpAndLandingSoundOnce", AshinMotionSoundsTest::Flags)

bool FAshinJumpSoundTest::RunTest(const FString& Parameters)
{
	using namespace AshinMotionSoundsTest;

	FAshinMotionSounds Sounds;
	TestTrue(TEXT("jump"), Sounds.Tick(Frame, Air(800.f)) == EAshinMotionSound::Jump);
	TestEqual(TEXT("one jump"), CountInSecond(Sounds, Air(800.f), EAshinMotionSound::Jump), 0);
	TestTrue(TEXT("landing"), Sounds.Tick(Frame, Ground(0.f)) == EAshinMotionSound::Land);

	TestTrue(TEXT("stepping off an edge is not a jump"), Sounds.Tick(Frame, Air(-10.f)) == EAshinMotionSound::None);
	TestTrue(TEXT("a bump is not a landing"), Sounds.Tick(Frame, Ground(0.f)) == EAshinMotionSound::None);

	Sounds.Tick(Frame, Air(800.f));
	FAshinMotion Hang = Air(0.f);
	Hang.bOnLedge = true;
	TestTrue(TEXT("ledge"), Sounds.Tick(Frame, Hang) == EAshinMotionSound::LedgeGrab);
	TestEqual(TEXT("one grab"), CountInSecond(Sounds, Hang, EAshinMotionSound::LedgeGrab), 0);
	return true;
}

#endif
