#include "Combat/AshinEnemyBrain.h"

FAshinEnemyBrain::FAshinEnemyBrain(const FAshinEnemyTuning& InTuning)
	: Tuning(InTuning)
	, Stamina(InTuning.Stamina)
{
}

void FAshinEnemyBrain::Tick(float DeltaSeconds, const FAshinEnemySenses& Senses)
{
	switch (State)
	{
	case EAshinEnemyState::Idle:
		if (Senses.bHeroInZone && Senses.bOnScreen)
		{
			AttackDirection = Senses.HeroDirection < 0 ? -1 : 1;
			TelegraphScale = Senses.bAssist ? Tuning.AssistTelegraphScale : 1.0f;
			EnterState(EAshinEnemyState::Telegraph);
		}
		return;

	case EAshinEnemyState::Telegraph:
		if (!Senses.bHeroInZone)
		{
			EnterState(EAshinEnemyState::Idle);
			return;
		}
		if (!Senses.bOnScreen)
		{
			return;
		}
		break;

	case EAshinEnemyState::Defeated:
		return;

	default:
		break;
	}

	Elapsed += DeltaSeconds;
	const float Duration = GetStateSeconds();
	if (Elapsed < Duration)
	{
		return;
	}

	const float Carried = Elapsed - Duration;
	switch (State)
	{
	case EAshinEnemyState::Telegraph:
		++AttackId;
		bAttackLanded = false;
		EnterState(EAshinEnemyState::Attack, Carried);
		break;
	case EAshinEnemyState::Attack:
		EnterState(EAshinEnemyState::Recovery, Carried);
		break;
	case EAshinEnemyState::Recovery:
		if (Tuning.bOpensOnlyAfterMiss && bAttackLanded)
		{
			EnterState(EAshinEnemyState::Idle);
		}
		else
		{
			EnterState(EAshinEnemyState::Vulnerable, Carried);
		}
		break;
	case EAshinEnemyState::Vulnerable:
	case EAshinEnemyState::Grounded:
		EnterState(EAshinEnemyState::Idle);
		break;
	default:
		break;
	}
}

EAshinHitResult FAshinEnemyBrain::ReceiveHit(EAshinWeapon Weapon, bool bFromFront)
{
	if (State == EAshinEnemyState::Defeated)
	{
		return EAshinHitResult::Ignored;
	}
	const bool bInAir = Tuning.bAirborne && State == EAshinEnemyState::Vulnerable;
	const bool bOpen = State == EAshinEnemyState::Vulnerable || State == EAshinEnemyState::Grounded;
	if (!bOpen || (Tuning.bFrontGuarded && bFromFront) || (bInAir && Weapon != EAshinWeapon::Sling))
	{
		return EAshinHitResult::Blocked;
	}

	--Stamina;
	if (Stamina > 0)
	{
		if (bInAir)
		{
			EnterState(EAshinEnemyState::Grounded);
		}
		return EAshinHitResult::Damaged;
	}
	EnterState(EAshinEnemyState::Defeated);
	return EAshinHitResult::Defeated;
}

void FAshinEnemyBrain::Reset()
{
	Stamina = Tuning.Stamina;
	EnterState(EAshinEnemyState::Idle);
}

float FAshinEnemyBrain::GetStateAlpha() const
{
	const float Duration = GetStateSeconds();
	return Duration > 0.0f ? FMath::Clamp(Elapsed / Duration, 0.0f, 1.0f) : 1.0f;
}

float FAshinEnemyBrain::GetStateSeconds() const
{
	switch (State)
	{
	case EAshinEnemyState::Telegraph:
		return Tuning.TelegraphSeconds * TelegraphScale;
	case EAshinEnemyState::Attack:
		return Tuning.AttackSeconds;
	case EAshinEnemyState::Recovery:
		return Tuning.RecoverySeconds;
	case EAshinEnemyState::Vulnerable:
		return Tuning.OpenSeconds;
	case EAshinEnemyState::Grounded:
		return Tuning.GroundedSeconds;
	default:
		return 0.0f;
	}
}

void FAshinEnemyBrain::EnterState(EAshinEnemyState NewState, float CarriedSeconds)
{
	State = NewState;
	Elapsed = CarriedSeconds;
}
