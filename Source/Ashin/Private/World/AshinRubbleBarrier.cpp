#include "World/AshinRubbleBarrier.h"

EAshinHitResult AAshinRubbleBarrier::ReceiveCombatHit_Implementation(EAshinWeapon Weapon)
{
	return Weapon == EAshinWeapon::Staff && HitByStaff() ? EAshinHitResult::Defeated : EAshinHitResult::Ignored;
}

bool AAshinRubbleBarrier::HitByStaff()
{
	return Complete();
}
