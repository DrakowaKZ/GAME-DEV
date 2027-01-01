#include "Combat/AshinCombatTuning.h"

FAshinEnemyTuning FAshinEnemyTuning::FlintSentinel()
{
	FAshinEnemyTuning Tuning;
	Tuning.TelegraphSeconds = 0.9f;
	Tuning.AttackSeconds = 0.35f;
	Tuning.OpenSeconds = 1.6f;
	Tuning.Stamina = 3;
	Tuning.AttackDistance = 250.0f;
	Tuning.bFrontGuarded = true;
	Tuning.bOpensOnlyAfterMiss = true;
	return Tuning;
}

FAshinEnemyTuning FAshinEnemyTuning::DustWhirl()
{
	FAshinEnemyTuning Tuning;
	Tuning.TelegraphSeconds = 1.0f;
	Tuning.AttackSeconds = 0.8f;
	Tuning.OpenSeconds = 1.6f;
	Tuning.GroundedSeconds = 1.6f;
	Tuning.Stamina = 2;
	Tuning.AttackDistance = 600.0f;
	Tuning.bAirborne = true;
	return Tuning;
}
