#include "Combat/AshinEncounterState.h"
#include "Combat/AshinEnemyBrain.h"
#include "Combat/AshinPlaneContact.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace AshinCombatEnemyTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;
	constexpr float Step = 0.01f;

	FAshinEnemySenses HeroInSight(int32 Direction = 1)
	{
		FAshinEnemySenses Senses;
		Senses.bHeroInZone = true;
		Senses.bOnScreen = true;
		Senses.HeroDirection = Direction;
		return Senses;
	}

	/** Seconds until the brain reaches the state, or -1 if it does not within ten seconds. */
	float TimeUntil(FAshinEnemyBrain& Brain, EAshinEnemyState Wanted, const FAshinEnemySenses& Senses)
	{
		for (int32 Index = 0; Index <= 1000; ++Index)
		{
			if (Brain.GetState() == Wanted)
			{
				return Index * Step;
			}
			Brain.Tick(Step, Senses);
		}
		return -1.0f;
	}

	bool IsNear(float Actual, float Expected)
	{
		return Actual > Expected - 2.5f * Step && Actual < Expected + 2.5f * Step;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinEnemyCycleTest, "Ashin.Combat.Enemy.RubbleRunnerCycle", AshinCombatEnemyTest::Flags)

bool FAshinEnemyCycleTest::RunTest(const FString& Parameters)
{
	using namespace AshinCombatEnemyTest;
	FAshinEnemyBrain Brain;
	const FAshinEnemySenses Senses = HeroInSight();

	TimeUntil(Brain, EAshinEnemyState::Telegraph, Senses);
	TestTrue(TEXT("0.8 s of preparation"), IsNear(TimeUntil(Brain, EAshinEnemyState::Attack, Senses), 0.8f));
	TestTrue(TEXT("0.8 s of charge"), IsNear(TimeUntil(Brain, EAshinEnemyState::Vulnerable, Senses), 0.8f));
	TestTrue(TEXT("open for 1.5 s, then the cycle repeats"), IsNear(TimeUntil(Brain, EAshinEnemyState::Telegraph, Senses), 1.5f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinEnemyAssistTest, "Ashin.Combat.Enemy.AssistAppliesToTheNextPreparation", AshinCombatEnemyTest::Flags)

bool FAshinEnemyAssistTest::RunTest(const FString& Parameters)
{
	using namespace AshinCombatEnemyTest;
	FAshinEnemyBrain Brain;
	const FAshinEnemySenses Normal = HeroInSight();
	FAshinEnemySenses Assisted = Normal;
	Assisted.bAssist = true;

	TimeUntil(Brain, EAshinEnemyState::Telegraph, Normal);
	TestTrue(TEXT("switch during preparation changes nothing yet"), IsNear(TimeUntil(Brain, EAshinEnemyState::Attack, Assisted), 0.8f));
	TimeUntil(Brain, EAshinEnemyState::Telegraph, Assisted);
	TestTrue(TEXT("next preparation lasts 1.2 s"), IsNear(TimeUntil(Brain, EAshinEnemyState::Attack, Assisted), 1.2f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinEnemyOffScreenTest, "Ashin.Combat.Enemy.NoAttackWhileOffScreen", AshinCombatEnemyTest::Flags)

bool FAshinEnemyOffScreenTest::RunTest(const FString& Parameters)
{
	using namespace AshinCombatEnemyTest;
	FAshinEnemyBrain Brain;
	FAshinEnemySenses Hidden = HeroInSight();
	Hidden.bOnScreen = false;

	TestTrue(TEXT("does not start preparing unseen"), TimeUntil(Brain, EAshinEnemyState::Telegraph, Hidden) < 0.0f);
	TimeUntil(Brain, EAshinEnemyState::Telegraph, HeroInSight());
	TestTrue(TEXT("preparation waits while unseen"), TimeUntil(Brain, EAshinEnemyState::Attack, Hidden) < 0.0f);
	TestTrue(TEXT("and goes on when seen"), TimeUntil(Brain, EAshinEnemyState::Attack, HeroInSight()) > 0.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinEnemyDirectionTest, "Ashin.Combat.Enemy.DirectionIsFixedAtPreparation", AshinCombatEnemyTest::Flags)

bool FAshinEnemyDirectionTest::RunTest(const FString& Parameters)
{
	using namespace AshinCombatEnemyTest;
	FAshinEnemyBrain Brain;
	TimeUntil(Brain, EAshinEnemyState::Telegraph, HeroInSight(-1));
	TimeUntil(Brain, EAshinEnemyState::Attack, HeroInSight(1));
	TestEqual(TEXT("hero jumped over, direction kept"), Brain.GetAttackDirection(), -1);

	const int32 FirstAttack = Brain.GetAttackId();
	TimeUntil(Brain, EAshinEnemyState::Telegraph, HeroInSight(1));
	TimeUntil(Brain, EAshinEnemyState::Attack, HeroInSight(1));
	TestEqual(TEXT("next attack turns to the hero"), Brain.GetAttackDirection(), 1);
	TestTrue(TEXT("next attack has a new id"), Brain.GetAttackId() != FirstAttack);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinEnemyLeaveTest, "Ashin.Combat.Enemy.HeroLeavingStopsThePreparation", AshinCombatEnemyTest::Flags)

bool FAshinEnemyLeaveTest::RunTest(const FString& Parameters)
{
	using namespace AshinCombatEnemyTest;
	FAshinEnemyBrain Brain;
	TimeUntil(Brain, EAshinEnemyState::Telegraph, HeroInSight());
	Brain.Tick(0.3f, HeroInSight());
	TestTrue(TEXT("was preparing"), Brain.GetState() == EAshinEnemyState::Telegraph);

	FAshinEnemySenses Gone = HeroInSight();
	Gone.bHeroInZone = false;
	Brain.Tick(Step, Gone);
	TestTrue(TEXT("back to waiting"), Brain.GetState() == EAshinEnemyState::Idle);
	TestTrue(TEXT("stays waiting"), TimeUntil(Brain, EAshinEnemyState::Attack, Gone) < 0.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinEnemyHitsTest, "Ashin.Combat.Enemy.OnlyOpenWindowTakesHits", AshinCombatEnemyTest::Flags)

bool FAshinEnemyHitsTest::RunTest(const FString& Parameters)
{
	using namespace AshinCombatEnemyTest;
	FAshinEnemyBrain Brain;
	const FAshinEnemySenses Senses = HeroInSight();

	TestTrue(TEXT("waiting: blocked"), Brain.ReceiveHit(EAshinWeapon::Staff) == EAshinHitResult::Blocked);
	TimeUntil(Brain, EAshinEnemyState::Telegraph, Senses);
	TestTrue(TEXT("preparing: blocked"), Brain.ReceiveHit(EAshinWeapon::Staff) == EAshinHitResult::Blocked);
	TimeUntil(Brain, EAshinEnemyState::Attack, Senses);
	TestTrue(TEXT("charging: blocked"), Brain.ReceiveHit(EAshinWeapon::Staff) == EAshinHitResult::Blocked);
	TestEqual(TEXT("no stamina lost"), Brain.GetStamina(), 2);

	TimeUntil(Brain, EAshinEnemyState::Vulnerable, Senses);
	TestTrue(TEXT("open: first hit"), Brain.ReceiveHit(EAshinWeapon::Staff) == EAshinHitResult::Damaged);
	TestTrue(TEXT("open: second hit finishes"), Brain.ReceiveHit(EAshinWeapon::Staff) == EAshinHitResult::Defeated);
	TestTrue(TEXT("the end is reported once"), Brain.ReceiveHit(EAshinWeapon::Staff) == EAshinHitResult::Ignored);
	TestTrue(TEXT("stays defeated"), TimeUntil(Brain, EAshinEnemyState::Telegraph, Senses) < 0.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinEnemyDamageKeptTest, "Ashin.Combat.Enemy.DamageCarriesOverUntilReset", AshinCombatEnemyTest::Flags)

bool FAshinEnemyDamageKeptTest::RunTest(const FString& Parameters)
{
	using namespace AshinCombatEnemyTest;
	FAshinEnemyBrain Brain;
	TimeUntil(Brain, EAshinEnemyState::Vulnerable, HeroInSight());
	Brain.ReceiveHit(EAshinWeapon::Staff);
	TimeUntil(Brain, EAshinEnemyState::Telegraph, HeroInSight());
	TestEqual(TEXT("next cycle keeps the damage"), Brain.GetStamina(), 1);

	Brain.Reset();
	TestEqual(TEXT("reset restores stamina"), Brain.GetStamina(), 2);
	TestTrue(TEXT("reset waits"), Brain.GetState() == EAshinEnemyState::Idle);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinEnemySlowFrameTest, "Ashin.Combat.Enemy.SlowFrameDoesNotSkipTheAttack", AshinCombatEnemyTest::Flags)

bool FAshinEnemySlowFrameTest::RunTest(const FString& Parameters)
{
	using namespace AshinCombatEnemyTest;
	FAshinEnemyBrain Brain;
	TimeUntil(Brain, EAshinEnemyState::Telegraph, HeroInSight());
	Brain.Tick(5.0f, HeroInSight());
	TestTrue(TEXT("a five second frame stops at the attack"), Brain.GetState() == EAshinEnemyState::Attack);
	TestTrue(TEXT("progress stays within 0..1"), Brain.GetStateAlpha() >= 0.0f && Brain.GetStateAlpha() <= 1.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinEncounterEntryTest, "Ashin.Combat.Encounter.OnlyFirstEntryRefillsHealth", AshinCombatEnemyTest::Flags)

bool FAshinEncounterEntryTest::RunTest(const FString& Parameters)
{
	FAshinEncounterState Encounter;
	TestTrue(TEXT("first entry refills"), Encounter.Enter());
	TestTrue(TEXT("active"), Encounter.IsActive());
	Encounter.Leave();
	TestFalse(TEXT("leaving stops the fight"), Encounter.IsActive());
	TestFalse(TEXT("leaving is not a victory"), Encounter.IsCompleted());
	TestFalse(TEXT("walking back in does not refill"), Encounter.Enter());
	TestTrue(TEXT("but the fight goes on"), Encounter.IsActive());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinEncounterCompleteTest, "Ashin.Combat.Encounter.CompletedOnceAndForGood", AshinCombatEnemyTest::Flags)

bool FAshinEncounterCompleteTest::RunTest(const FString& Parameters)
{
	FAshinEncounterState Encounter;
	Encounter.Enter();
	TestTrue(TEXT("victory is new"), Encounter.Complete());
	TestFalse(TEXT("victory is recorded once"), Encounter.Complete());

	// The last strike and Ashin's defeat can fall on the same frame: the victory stands.
	Encounter.Restart();
	TestTrue(TEXT("a restart keeps the victory"), Encounter.IsCompleted());
	TestFalse(TEXT("nothing to refill"), Encounter.Enter());
	TestFalse(TEXT("the fight does not start again"), Encounter.IsActive());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinEncounterRestoreTest, "Ashin.Combat.Encounter.RestoreFollowsTheSave", AshinCombatEnemyTest::Flags)

bool FAshinEncounterRestoreTest::RunTest(const FString& Parameters)
{
	FAshinEncounterState Encounter;
	Encounter.RestoreCompleted(true);
	Encounter.Enter();
	TestFalse(TEXT("a finished encounter stays quiet"), Encounter.IsActive());

	Encounter.RestoreCompleted(false);
	TestTrue(TEXT("a chapter replay starts it anew"), Encounter.Enter());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinContactSweepTest, "Ashin.Combat.Contact.ChargeCannotJumpThroughOnASlowFrame", AshinCombatEnemyTest::Flags)

bool FAshinContactSweepTest::RunTest(const FString& Parameters)
{
	const FAshinPlaneBody Hero{0.0f, 88.0f, 34.0f, 88.0f};
	TestTrue(TEXT("passed through to the right"), AshinCombat::IsSweptContact({200.0f, 33.0f, 33.0f, 33.0f}, -200.0f, Hero));
	TestTrue(TEXT("passed through to the left"), AshinCombat::IsSweptContact({-200.0f, 33.0f, 33.0f, 33.0f}, 200.0f, Hero));
	TestTrue(TEXT("standing contact"), AshinCombat::IsSweptContact({60.0f, 33.0f, 33.0f, 33.0f}, 60.0f, Hero));
	TestFalse(TEXT("stopped short"), AshinCombat::IsSweptContact({-70.0f, 33.0f, 33.0f, 33.0f}, -200.0f, Hero));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinContactJumpTest, "Ashin.Combat.Contact.JumpClearsTheCharge", AshinCombatEnemyTest::Flags)

bool FAshinContactJumpTest::RunTest(const FString& Parameters)
{
	const FAshinPlaneBody Charge{200.0f, 33.0f, 33.0f, 33.0f};
	TestFalse(TEXT("feet 70 cm up: clear of a 66 cm body"), AshinCombat::IsSweptContact(Charge, -200.0f, {0.0f, 158.0f, 34.0f, 88.0f}));
	TestTrue(TEXT("feet 60 cm up: hit"), AshinCombat::IsSweptContact(Charge, -200.0f, {0.0f, 148.0f, 34.0f, 88.0f}));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinSentinelCycleTest, "Ashin.Combat.Enemy.FlintSentinelCycle", AshinCombatEnemyTest::Flags)

bool FAshinSentinelCycleTest::RunTest(const FString& Parameters)
{
	using namespace AshinCombatEnemyTest;
	FAshinEnemyBrain Brain(FAshinEnemyTuning::FlintSentinel());
	const FAshinEnemySenses Senses = HeroInSight();

	TimeUntil(Brain, EAshinEnemyState::Telegraph, Senses);
	TestTrue(TEXT("0.9 s of preparation"), IsNear(TimeUntil(Brain, EAshinEnemyState::Attack, Senses), 0.9f));
	TestTrue(TEXT("0.35 s of lunge"), IsNear(TimeUntil(Brain, EAshinEnemyState::Vulnerable, Senses), 0.35f));
	TestTrue(TEXT("open for 1.6 s after a miss"), IsNear(TimeUntil(Brain, EAshinEnemyState::Telegraph, Senses), 1.6f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinSentinelPlateTest, "Ashin.Combat.Enemy.FlintSentinelPlateCoversTheFront", AshinCombatEnemyTest::Flags)

bool FAshinSentinelPlateTest::RunTest(const FString& Parameters)
{
	using namespace AshinCombatEnemyTest;
	FAshinEnemyBrain Brain(FAshinEnemyTuning::FlintSentinel());
	const FAshinEnemySenses Senses = HeroInSight();

	TimeUntil(Brain, EAshinEnemyState::Telegraph, Senses);
	TestEqual(TEXT("closed from behind too while preparing"), Brain.ReceiveHit(EAshinWeapon::Staff, /*bFromFront=*/false), EAshinHitResult::Blocked);
	TimeUntil(Brain, EAshinEnemyState::Vulnerable, Senses);
	TestEqual(TEXT("open window: the plate stops a front hit"), Brain.ReceiveHit(EAshinWeapon::Staff, true), EAshinHitResult::Blocked);
	TestEqual(TEXT("blocked hit costs nothing"), Brain.GetStamina(), 3);
	TestEqual(TEXT("first from behind"), Brain.ReceiveHit(EAshinWeapon::Staff, false), EAshinHitResult::Damaged);
	TestEqual(TEXT("second"), Brain.ReceiveHit(EAshinWeapon::Staff, false), EAshinHitResult::Damaged);
	TestEqual(TEXT("third defeats"), Brain.ReceiveHit(EAshinWeapon::Staff, false), EAshinHitResult::Defeated);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinRunnerHasNoPlateTest, "Ashin.Combat.Enemy.RubbleRunnerIsOpenFromTheFront", AshinCombatEnemyTest::Flags)

bool FAshinRunnerHasNoPlateTest::RunTest(const FString& Parameters)
{
	using namespace AshinCombatEnemyTest;
	FAshinEnemyBrain Brain;
	TimeUntil(Brain, EAshinEnemyState::Attack, HeroInSight());
	Brain.NotifyAttackLanded();
	TestTrue(TEXT("opens even after it touched the hero"), TimeUntil(Brain, EAshinEnemyState::Vulnerable, HeroInSight()) > 0.0f);
	TestEqual(TEXT("front hit counts"), Brain.ReceiveHit(EAshinWeapon::Staff, true), EAshinHitResult::Damaged);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinSentinelMissTest, "Ashin.Combat.Enemy.FlintSentinelOpensOnlyAfterAMiss", AshinCombatEnemyTest::Flags)

bool FAshinSentinelMissTest::RunTest(const FString& Parameters)
{
	using namespace AshinCombatEnemyTest;
	FAshinEnemyBrain Brain(FAshinEnemyTuning::FlintSentinel());
	const FAshinEnemySenses Senses = HeroInSight();

	TimeUntil(Brain, EAshinEnemyState::Attack, Senses);
	Brain.NotifyAttackLanded();
	TestTrue(TEXT("lunge hit: goes straight to the next preparation"), IsNear(TimeUntil(Brain, EAshinEnemyState::Telegraph, Senses), 0.35f));
	TimeUntil(Brain, EAshinEnemyState::Attack, Senses);
	TestTrue(TEXT("the next miss opens it"), IsNear(TimeUntil(Brain, EAshinEnemyState::Vulnerable, Senses), 0.35f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinWhirlCycleTest, "Ashin.Combat.Enemy.DustWhirlCycle", AshinCombatEnemyTest::Flags)

bool FAshinWhirlCycleTest::RunTest(const FString& Parameters)
{
	using namespace AshinCombatEnemyTest;
	FAshinEnemyBrain Brain(FAshinEnemyTuning::DustWhirl());
	const FAshinEnemySenses Senses = HeroInSight();

	TimeUntil(Brain, EAshinEnemyState::Telegraph, Senses);
	TestTrue(TEXT("1.0 s of preparation"), IsNear(TimeUntil(Brain, EAshinEnemyState::Attack, Senses), 1.0f));
	TestTrue(TEXT("0.8 s of gust"), IsNear(TimeUntil(Brain, EAshinEnemyState::Vulnerable, Senses), 0.8f));
	TestTrue(TEXT("1.6 s for the throw"), IsNear(TimeUntil(Brain, EAshinEnemyState::Telegraph, Senses), 1.6f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinWhirlStaffTest, "Ashin.Combat.Enemy.DustWhirlSlingThenStaff", AshinCombatEnemyTest::Flags)

bool FAshinWhirlStaffTest::RunTest(const FString& Parameters)
{
	using namespace AshinCombatEnemyTest;
	FAshinEnemyBrain Brain(FAshinEnemyTuning::DustWhirl());
	const FAshinEnemySenses Senses = HeroInSight();

	TimeUntil(Brain, EAshinEnemyState::Telegraph, Senses);
	TestEqual(TEXT("closed centre stops the stone"), Brain.ReceiveHit(EAshinWeapon::Sling), EAshinHitResult::Blocked);
	TimeUntil(Brain, EAshinEnemyState::Vulnerable, Senses);
	TestEqual(TEXT("staff does nothing to it in the air"), Brain.ReceiveHit(EAshinWeapon::Staff), EAshinHitResult::Blocked);
	TestEqual(TEXT("stone hits the open centre"), Brain.ReceiveHit(EAshinWeapon::Sling), EAshinHitResult::Damaged);
	TestEqual(TEXT("it comes down"), Brain.GetState(), EAshinEnemyState::Grounded);
	TestEqual(TEXT("staff finishes it"), Brain.ReceiveHit(EAshinWeapon::Staff), EAshinHitResult::Defeated);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinWhirlSecondStoneTest, "Ashin.Combat.Enemy.DustWhirlTakesOffAndFallsToASecondStone", AshinCombatEnemyTest::Flags)

bool FAshinWhirlSecondStoneTest::RunTest(const FString& Parameters)
{
	using namespace AshinCombatEnemyTest;
	FAshinEnemyBrain Brain(FAshinEnemyTuning::DustWhirl());
	const FAshinEnemySenses Senses = HeroInSight();

	TimeUntil(Brain, EAshinEnemyState::Vulnerable, Senses);
	Brain.ReceiveHit(EAshinWeapon::Sling);
	TestEqual(TEXT("down"), Brain.GetState(), EAshinEnemyState::Grounded);
	TestTrue(TEXT("down for 1.6 s"), IsNear(TimeUntil(Brain, EAshinEnemyState::Telegraph, Senses), 1.6f));
	TestEqual(TEXT("damage stays"), Brain.GetStamina(), 1);
	TimeUntil(Brain, EAshinEnemyState::Vulnerable, Senses);
	TestEqual(TEXT("second stone finishes it"), Brain.ReceiveHit(EAshinWeapon::Sling), EAshinHitResult::Defeated);
	return true;
}

#endif
