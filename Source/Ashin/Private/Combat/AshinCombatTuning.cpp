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
