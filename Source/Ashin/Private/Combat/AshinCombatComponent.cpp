#include "Combat/AshinCombatComponent.h"

#include "Combat/AshinCombatTarget.h"
#include "Core/Progress/AshinProgressSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

UAshinCombatComponent::UAshinCombatComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UAshinCombatComponent::BeginPlay()
{
	// Tuning may be overridden in a Blueprint, so the logic is built from it here and not in the constructor.
	Health = FAshinHeroHealth(Tuning);
	Staff = FAshinStaffAttack(Tuning);
	RollGuard = FAshinRollGuard(Tuning);
	Super::BeginPlay();
}

void UAshinCombatComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	Health.Tick(DeltaTime);
	Staff.Tick(DeltaTime);
	RollGuard.Update(GetRollElapsed(), bAssist);
	if (Staff.IsActive())
	{
		StrikeWithStaff();
	}
}

bool UAshinCombatComponent::TryStaffAttack()
{
	if (Health.IsDepleted() || GetRollElapsed() >= 0.0f || !HasStaff() || !Staff.TryStart())
	{
		return false;
	}
	OnStaffStarted.Broadcast();
	return true;
}

bool UAshinCombatComponent::ReceiveAttack(float SourceX)
{
	if (RollGuard.IsProtected(GetRollElapsed()) || !Health.TryDamage())
	{
		return false;
	}
	Staff.Cancel();
	BroadcastHealth();
	OnHurt.Broadcast(GetOwner()->GetActorLocation().X < SourceX ? -1 : 1);
	if (Health.IsDepleted())
	{
		OnDefeated.Broadcast();
	}
	return true;
}

void UAshinCombatComponent::RefillHealth()
{
	Health.Refill();
	BroadcastHealth();
}

void UAshinCombatComponent::SetInCombat(bool bNewInCombat)
{
	if (bInCombat != bNewInCombat)
	{
		bInCombat = bNewInCombat;
		OnInCombatChanged.Broadcast(bInCombat);
	}
}

bool UAshinCombatComponent::HasStaff() const
{
	if (bStaffWithoutPickup)
	{
		return true;
	}
	const UWorld* World = GetWorld();
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	const UAshinProgressSubsystem* Progress = GameInstance ? GameInstance->GetSubsystem<UAshinProgressSubsystem>() : nullptr;
	return Progress && Progress->HasFact(FGameplayTag::RequestGameplayTag(FName(TEXT("act1.item.staff"))));
}

float UAshinCombatComponent::GetRollElapsed() const
{
	return RollElapsedSource.IsBound() ? RollElapsedSource.Execute() : FAshinRollGuard::NotRolling;
}

void UAshinCombatComponent::StrikeWithStaff()
{
	AActor* Owner = GetOwner();
	const float Facing = Owner->GetActorForwardVector().X < 0.0 ? -1.0f : 1.0f;
	const FVector HalfSize(Tuning.StaffRange * 0.5f, Tuning.StaffHalfDepth, Tuning.StaffHeight * 0.5f);

	FVector Center = Owner->GetActorLocation();
	Center.X += Facing * HalfSize.X;
	Center.Z += HalfSize.Z - Owner->GetSimpleCollisionHalfHeight();

	FCollisionQueryParams Params(SCENE_QUERY_STAT(AshinStaffStrike), /*bTraceComplex=*/false, Owner);
	TArray<FOverlapResult> Overlaps;
	GetWorld()->OverlapMultiByObjectType(
		Overlaps,
		Center,
		FQuat::Identity,
		FCollisionObjectQueryParams(FCollisionObjectQueryParams::AllObjects),
		FCollisionShape::MakeBox(HalfSize),
		Params);

	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Target = Overlap.GetActor();
		if (!Target || !Target->Implements<UAshinCombatTarget>() || !Staff.TryRegisterHit(Target->GetUniqueID()))
		{
			continue;
		}
		const FVector TargetLocation = Target->GetActorLocation();
		const EAshinHitResult Result = IAshinCombatTarget::Execute_ReceiveCombatHit(Target, EAshinWeapon::Staff);
		if (Result != EAshinHitResult::Ignored)
		{
			OnStrikeLanded.Broadcast(Result, TargetLocation);
		}
	}
}

void UAshinCombatComponent::BroadcastHealth()
{
	OnHealthChanged.Broadcast(Health.GetCurrent(), Tuning.MaxHealth);
}
