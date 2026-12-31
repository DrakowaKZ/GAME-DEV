#include "World/AshinPracticeShield.h"

#include "Components/StaticMeshComponent.h"

AAshinPracticeShield::AAshinPracticeShield()
{
	// Stands on the path and must not stop Ashin.
	Mesh->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
}

EAshinHitResult AAshinPracticeShield::ReceiveCombatHit_Implementation(EAshinWeapon Weapon)
{
	if (Weapon != EAshinWeapon::Sling)
	{
		return EAshinHitResult::Blocked;
	}
	Complete();
	return EAshinHitResult::Damaged;
}

void AAshinPracticeShield::ApplyState(bool bDone, bool bInstant)
{
	// The base class would hide it, but practice goes on after the first hit.
	if (bDone && !bInstant)
	{
		OnCompleted();
	}
}
