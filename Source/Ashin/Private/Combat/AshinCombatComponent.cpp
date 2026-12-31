#include "Combat/AshinCombatComponent.h"

#include "Combat/AshinCombatTarget.h"
#include "Combat/AshinScreenCheck.h"
#include "Combat/AshinSlingStone.h"
#include "Combat/AshinSlingTargeting.h"
#include "Core/Progress/AshinProgressSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/HitResult.h"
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
	Sling = FAshinSlingAttack(Tuning);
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
	const bool bReleased = Sling.Tick(DeltaTime);
	if (bReleased)
	{
		ReleaseStone();
	}
	if (!Sling.IsPreparing())
	{
		UpdateSlingTarget();
	}
}

bool UAshinCombatComponent::TryStaffAttack()
{
	if (Health.IsDepleted() || GetRollElapsed() >= 0.0f || Sling.IsPreparing() || !HasStaff() || !Staff.TryStart())
	{
		return false;
	}
	OnStaffStarted.Broadcast();
	return true;
}

bool UAshinCombatComponent::TrySlingAttack()
{
	if (Health.IsDepleted() || GetRollElapsed() >= 0.0f || Staff.IsRunning() || !HasSling() || !Sling.TryStart())
	{
		return false;
	}
	OnSlingStarted.Broadcast();
	return true;
}

bool UAshinCombatComponent::ReceiveAttack(float SourceX)
{
	if (RollGuard.IsProtected(GetRollElapsed()) || !Health.TryDamage())
	{
		return false;
	}
	Staff.Cancel();
	Sling.Cancel();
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
	return bStaffWithoutPickup || HasFact(TEXT("act1.item.staff"));
}

bool UAshinCombatComponent::HasSling() const
{
	return bSlingWithoutPickup || HasFact(TEXT("act1.item.sling"));
}

bool UAshinCombatComponent::HasFact(FName Fact) const
{
	const UWorld* World = GetWorld();
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	const UAshinProgressSubsystem* Progress = GameInstance ? GameInstance->GetSubsystem<UAshinProgressSubsystem>() : nullptr;
	return Progress && Progress->HasFact(FGameplayTag::RequestGameplayTag(Fact));
}

AActor* UAshinCombatComponent::GetSlingTarget() const
{
	return SlingTarget.Get();
}

int32 UAshinCombatComponent::GetFacing() const
{
	return GetOwner()->GetActorForwardVector().X < 0.0 ? -1 : 1;
}

float UAshinCombatComponent::GetRollElapsed() const
{
	return RollElapsedSource.IsBound() ? RollElapsedSource.Execute() : FAshinRollGuard::NotRolling;
}

void UAshinCombatComponent::StrikeWithStaff()
{
	AActor* Owner = GetOwner();
	const FVector HalfSize(Tuning.StaffRange * 0.5f, Tuning.StaffHalfDepth, Tuning.StaffHeight * 0.5f);

	FVector Center = Owner->GetActorLocation();
	Center.X += GetFacing() * HalfSize.X;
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
		ReportStrike(*Target, EAshinWeapon::Staff, Target->GetActorLocation());
	}
}

void UAshinCombatComponent::ReportStrike(AActor& Target, EAshinWeapon Weapon, const FVector& Location)
{
	const EAshinHitResult Result = IAshinCombatTarget::Execute_ReceiveCombatHit(&Target, Weapon);
	if (Result != EAshinHitResult::Ignored)
	{
		OnStrikeLanded.Broadcast(Result, Location);
	}
}

bool UAshinCombatComponent::CanSlingSee(const AActor& Target) const
{
	const FVector Aim = Target.GetActorLocation();
	if (Target.IsHidden() || !AshinCombat::IsOnScreen(*GetWorld(), Aim))
	{
		return false;
	}
	FCollisionQueryParams Params(SCENE_QUERY_STAT(AshinSlingSight), /*bTraceComplex=*/false, GetOwner());
	Params.AddIgnoredActor(&Target);
	FHitResult Wall;
	return !GetWorld()->LineTraceSingleByObjectType(
		Wall, GetOwner()->GetActorLocation(), Aim, FCollisionObjectQueryParams(ECC_WorldStatic), Params);
}

AActor* UAshinCombatComponent::FindSlingTarget() const
{
	const FVector Origin = GetOwner()->GetActorLocation();
	TArray<FOverlapResult> Overlaps;
	GetWorld()->OverlapMultiByObjectType(
		Overlaps,
		Origin,
		FQuat::Identity,
		FCollisionObjectQueryParams(FCollisionObjectQueryParams::AllObjects),
		FCollisionShape::MakeSphere(Tuning.SlingRange),
		FCollisionQueryParams(SCENE_QUERY_STAT(AshinSlingTargets), /*bTraceComplex=*/false, GetOwner()));

	TArray<AActor*> Targets;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Target = Overlap.GetActor();
		if (Target && Target->Implements<UAshinCombatTarget>())
		{
			Targets.AddUnique(Target);
		}
	}
	// By name, so equal distances give the same choice in every session.
	Targets.Sort([](const AActor& A, const AActor& B) { return A.GetFName().LexicalLess(B.GetFName()); });

	TArray<FAshinSlingCandidate> Candidates;
	for (const AActor* Target : Targets)
	{
		const FVector Location = Target->GetActorLocation();
		Candidates.Add({static_cast<float>(Location.X), static_cast<float>(Location.Z), CanSlingSee(*Target)});
	}
	const int32 Index = AshinCombat::PickSlingTarget(
		Candidates, static_cast<float>(Origin.X), static_cast<float>(Origin.Z), GetFacing(), Tuning.SlingRange);
	return Index == INDEX_NONE ? nullptr : Targets[Index];
}

void UAshinCombatComponent::UpdateSlingTarget()
{
	AActor* Found = !Health.IsDepleted() && HasSling() ? FindSlingTarget() : nullptr;
	if (Found != SlingTarget.Get())
	{
		SlingTarget = Found;
		OnSlingTargetChanged.Broadcast(Found);
	}
}

void UAshinCombatComponent::ReleaseStone()
{
	// A target that hid or vanished during the preparation is a miss: the stone goes straight ahead.
	AActor* Target = SlingTarget.Get();
	if (Target && !CanSlingSee(*Target))
	{
		Target = nullptr;
	}
	const AActor* Owner = GetOwner();
	if (AAshinSlingStone* Stone = GetWorld()->SpawnActor<AAshinSlingStone>(Owner->GetActorLocation(), FRotator::ZeroRotator))
	{
		Stone->Launch(this, Target, GetFacing(), Tuning.SlingStoneSpeed, Tuning.SlingRange);
	}
	OnSlingReleased.Broadcast();
}

void UAshinCombatComponent::ResolveStone(AActor* Target, const FVector& Location)
{
	if (Target && Target->Implements<UAshinCombatTarget>())
	{
		ReportStrike(*Target, EAshinWeapon::Sling, Location);
	}
}

void UAshinCombatComponent::BroadcastHealth()
{
	OnHealthChanged.Broadcast(Health.GetCurrent(), Tuning.MaxHealth);
}
