#include "Combat/AshinHeroHealth.h"
#include "Combat/AshinRollGuard.h"
#include "Combat/AshinStaffAttack.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace AshinCombatHeroTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;
	constexpr uint32 FirstTarget = 1;
	constexpr uint32 SecondTarget = 2;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinHealthProtectionTest, "Ashin.Combat.Health.ProtectionLasts085Seconds", AshinCombatHeroTest::Flags)

bool FAshinHealthProtectionTest::RunTest(const FString& Parameters)
{
	FAshinHeroHealth Health;
	TestEqual(TEXT("starts full"), Health.GetCurrent(), 4);
	TestTrue(TEXT("first hit counts"), Health.TryDamage());

	Health.Tick(0.84f);
	TestFalse(TEXT("0.84 s: still protected"), Health.TryDamage());
	Health.Tick(0.02f);
	TestTrue(TEXT("0.86 s: hit counts"), Health.TryDamage());
	TestEqual(TEXT("two divisions left"), Health.GetCurrent(), 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinHealthDepletedTest, "Ashin.Combat.Health.FourHitsDeplete", AshinCombatHeroTest::Flags)

bool FAshinHealthDepletedTest::RunTest(const FString& Parameters)
{
	FAshinHeroHealth Health;
	for (int32 Hit = 0; Hit < 4; ++Hit)
	{
		TestFalse(TEXT("alive before the hit"), Health.IsDepleted());
		TestTrue(TEXT("hit counts"), Health.TryDamage());
		Health.Tick(1.0f);
	}
	TestTrue(TEXT("depleted after four"), Health.IsDepleted());
	TestFalse(TEXT("fifth hit is refused"), Health.TryDamage());
	TestEqual(TEXT("never below zero"), Health.GetCurrent(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinHealthRefillTest, "Ashin.Combat.Health.RefillClearsProtection", AshinCombatHeroTest::Flags)

bool FAshinHealthRefillTest::RunTest(const FString& Parameters)
{
	FAshinHeroHealth Health;
	Health.TryDamage();
	Health.Refill();
	TestEqual(TEXT("full again"), Health.GetCurrent(), 4);
	TestFalse(TEXT("no protection left over"), Health.IsProtected());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinStaffPhasesTest, "Ashin.Combat.Staff.ActiveFrom015To025", AshinCombatHeroTest::Flags)

bool FAshinStaffPhasesTest::RunTest(const FString& Parameters)
{
	FAshinStaffAttack Staff;
	TestTrue(TEXT("starts"), Staff.TryStart());
	Staff.Tick(0.14f);
	TestFalse(TEXT("0.14 s: windup"), Staff.IsActive());
	Staff.Tick(0.02f);
	TestTrue(TEXT("0.16 s: active"), Staff.IsActive());
	Staff.Tick(0.08f);
	TestTrue(TEXT("0.24 s: active"), Staff.IsActive());
	Staff.Tick(0.02f);
	Staff.Tick(0.01f);
	TestFalse(TEXT("0.27 s: recovery"), Staff.IsActive());
	TestFalse(TEXT("no second swing during recovery"), Staff.TryStart());
	Staff.Tick(0.22f);
	TestFalse(TEXT("0.49 s: still recovering"), Staff.TryStart());
	Staff.Tick(0.02f);
	TestTrue(TEXT("0.51 s: next swing"), Staff.TryStart());
	TestFalse(TEXT("new swing starts in windup"), Staff.IsActive());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinStaffSingleHitTest, "Ashin.Combat.Staff.TargetCountsOncePerSwing", AshinCombatHeroTest::Flags)

bool FAshinStaffSingleHitTest::RunTest(const FString& Parameters)
{
	using namespace AshinCombatHeroTest;
	FAshinStaffAttack Staff;
	TestFalse(TEXT("no hit without a swing"), Staff.TryRegisterHit(FirstTarget));

	Staff.TryStart();
	Staff.Tick(0.2f);
	TestTrue(TEXT("first contact"), Staff.TryRegisterHit(FirstTarget));
	TestFalse(TEXT("same swing, same target"), Staff.TryRegisterHit(FirstTarget));
	TestTrue(TEXT("same swing, other target"), Staff.TryRegisterHit(SecondTarget));

	Staff.Tick(1.0f);
	Staff.TryStart();
	Staff.Tick(0.2f);
	TestTrue(TEXT("next swing counts again"), Staff.TryRegisterHit(FirstTarget));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinStaffSlowFrameTest, "Ashin.Combat.Staff.SlowFrameKeepsActivePhase", AshinCombatHeroTest::Flags)

bool FAshinStaffSlowFrameTest::RunTest(const FString& Parameters)
{
	FAshinStaffAttack Staff;
	Staff.TryStart();
	Staff.Tick(0.6f);
	TestTrue(TEXT("one long frame still strikes"), Staff.IsActive());
	TestTrue(TEXT("and the strike can land"), Staff.TryRegisterHit(AshinCombatHeroTest::FirstTarget));
	Staff.Tick(0.016f);
	TestFalse(TEXT("only once"), Staff.IsActive());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinStaffCancelTest, "Ashin.Combat.Staff.CancelStopsTheStrike", AshinCombatHeroTest::Flags)

bool FAshinStaffCancelTest::RunTest(const FString& Parameters)
{
	FAshinStaffAttack Staff;
	Staff.TryStart();
	Staff.Tick(0.1f);
	Staff.Cancel();
	Staff.Tick(0.1f);
	TestFalse(TEXT("no strike after a cancel"), Staff.IsActive());
	TestTrue(TEXT("a new swing is available"), Staff.TryStart());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinRollWindowTest, "Ashin.Combat.Roll.ProtectsFrom007To024", AshinCombatHeroTest::Flags)

bool FAshinRollWindowTest::RunTest(const FString& Parameters)
{
	const FAshinRollGuard Guard;
	TestFalse(TEXT("0.06 s: hurts"), Guard.IsProtected(0.06f));
	TestTrue(TEXT("0.07 s: protected"), Guard.IsProtected(0.07f));
	TestTrue(TEXT("0.23 s: protected"), Guard.IsProtected(0.23f));
	TestFalse(TEXT("0.24 s: hurts"), Guard.IsProtected(0.24f));
	TestFalse(TEXT("not rolling: hurts"), Guard.IsProtected(FAshinRollGuard::NotRolling));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinRollAssistTest, "Ashin.Combat.Roll.AssistWaitsForTheRollToEnd", AshinCombatHeroTest::Flags)

bool FAshinRollAssistTest::RunTest(const FString& Parameters)
{
	FAshinRollGuard Guard;
	Guard.Update(0.10f, /*bAssist=*/true);
	TestFalse(TEXT("switched during a roll: this roll keeps its window"), Guard.IsProtected(0.30f));
	Guard.Update(FAshinRollGuard::NotRolling, true);
	Guard.Update(0.10f, true);
	TestFalse(TEXT("0.06 s: hurts"), Guard.IsProtected(0.06f));
	TestTrue(TEXT("0.31 s: next roll has the longer window"), Guard.IsProtected(0.31f));
	TestFalse(TEXT("0.32 s: hurts"), Guard.IsProtected(0.32f));
	Guard.Update(0.10f, false);
	TestTrue(TEXT("switched off during a roll: still long"), Guard.IsProtected(0.31f));
	Guard.Update(FAshinRollGuard::NotRolling, false);
	TestFalse(TEXT("then short again"), Guard.IsProtected(0.31f));
	return true;
}

#endif
