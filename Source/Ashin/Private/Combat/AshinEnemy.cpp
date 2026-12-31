#include "Combat/AshinEnemy.h"

#include "AshinLog.h"
#include "Combat/AshinCombatComponent.h"
#include "Combat/AshinPlaneContact.h"
#include "Components/CapsuleComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/HitResult.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

namespace
{
	/** Gap that keeps a horizontal sweep from catching the floor. */
	constexpr float FloorClearance = 2.0f;
	constexpr float FloorSearchDistance = 200.0f;

	FAshinPlaneBody MakePlaneBody(const AActor& Actor)
	{
		float Radius = 0.0f;
		float HalfHeight = 0.0f;
		Actor.GetSimpleCollisionCylinder(Radius, HalfHeight);
		const FVector Location = Actor.GetActorLocation();
		return {static_cast<float>(Location.X), static_cast<float>(Location.Z), Radius, HalfHeight};
	}
}

AAshinEnemy::AAshinEnemy()
{
	PrimaryActorTick.bCanEverTick = true;

	Body = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Body"));
	Body->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Body->SetCollisionObjectType(ECC_WorldDynamic);
	// Ashin and enemies pass through each other; only level geometry stops a charge.
	Body->SetCollisionResponseToAllChannels(ECR_Ignore);
	Body->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	RootComponent = Body;

	Pose = CreateDefaultSubobject<USceneComponent>(TEXT("Pose"));
	Pose->SetupAttachment(Body);

	Mesh = CreateDefaultSubobject<UPoseableMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Pose);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AAshinEnemy::BeginPlay()
{
	Super::BeginPlay();

	Brain = FAshinEnemyBrain(Tuning);
	Mesh->SetRelativeLocation(FVector(0.0f, 0.0f, -Body->GetScaledCapsuleHalfHeight() - FloorClearance));
	if (USkeletalMesh* LoadedMesh = MeshAsset.LoadSynchronous())
	{
		Mesh->SetSkinnedAssetAndUpdate(LoadedMesh);
	}
	else
	{
		UE_LOG(LogAshin, Warning, TEXT("%s: model %s is missing, run tools/import/import_act1.py"), *GetName(), *MeshAsset.ToString());
	}
	PlaceOnFloor();
	StartLocation = GetActorLocation();
}

void AAshinEnemy::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const EAshinEnemyState PreviousState = Brain.GetState();
	Brain.Tick(DeltaSeconds, BuildSenses());
	const EAshinEnemyState NewState = Brain.GetState();

	if (NewState == EAshinEnemyState::Attack)
	{
		if (PreviousState != EAshinEnemyState::Attack)
		{
			ChargeStartX = GetActorLocation().X;
		}
		MoveCharge(Brain.GetStateAlpha());
	}
	else if (PreviousState == EAshinEnemyState::Attack)
	{
		MoveCharge(1.0f);
	}

	AnnounceState(PreviousState);
	UpdatePose();
}

EAshinHitResult AAshinEnemy::ReceiveCombatHit_Implementation(EAshinWeapon Weapon)
{
	// Outside a running encounter nothing counts, so an enemy cannot be worn down from beyond the zone.
	if (!Hero.IsValid())
	{
		return EAshinHitResult::Ignored;
	}

	const EAshinEnemyState PreviousState = Brain.GetState();
	const EAshinHitResult Result = Brain.ReceiveHit(Weapon, IsHeroInFront());
	AnnounceState(PreviousState);
	if (Result == EAshinHitResult::Defeated)
	{
		Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		OnDefeated.Broadcast();
	}
	return Result;
}

void AAshinEnemy::Engage(UAshinCombatComponent* InHero, float InMinX, float InMaxX)
{
	Hero = InHero;
	MinX = InMinX;
	MaxX = InMaxX;
}

void AAshinEnemy::Disengage()
{
	Hero.Reset();
	if (Brain.GetState() != EAshinEnemyState::Defeated)
	{
		const EAshinEnemyState PreviousState = Brain.GetState();
		Brain.Reset();
		AnnounceState(PreviousState);
	}
}

void AAshinEnemy::ResetToStart()
{
	Hero.Reset();
	const EAshinEnemyState PreviousState = Brain.GetState();
	Brain.Reset();
	SetActorHiddenInGame(false);
	SetActorTickEnabled(true);
	Body->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	SetActorLocation(StartLocation);
	AnnounceState(PreviousState);
	UpdatePose();
}

void AAshinEnemy::RemoveAsFinished()
{
	Hero.Reset();
	SetActorHiddenInGame(true);
	SetActorTickEnabled(false);
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AAshinEnemy::PoseAroundCentre(float Pitch)
{
	Pose->SetRelativeLocationAndRotation(FVector::ZeroVector, FRotator(Pitch, Brain.GetAttackDirection() < 0 ? 180.0f : 0.0f, 0.0f));
	Pose->SetRelativeScale3D(FVector::OneVector);
}

void AAshinEnemy::PoseAroundFeet(float Pitch, float HeightScale)
{
	PoseAroundCentre(Pitch);
	const FVector Feet(0.0f, 0.0f, -Body->GetScaledCapsuleHalfHeight());
	Pose->SetRelativeScale3D(FVector(1.0f, 1.0f, HeightScale));
	Pose->SetRelativeLocation(Feet - Pose->GetRelativeRotation().RotateVector(Feet * HeightScale));
}

float AAshinEnemy::GetChargeTravel() const
{
	return FMath::Abs(static_cast<float>(GetActorLocation().X) - ChargeStartX);
}

bool AAshinEnemy::IsOnScreen() const
{
	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	if (!Player)
	{
		return false;
	}
	FVector2D Screen;
	int32 Width = 0;
	int32 Height = 0;
	Player->GetViewportSize(Width, Height);
	return Player->ProjectWorldLocationToScreen(GetActorLocation(), Screen)
		&& Screen.X >= 0.0 && Screen.X <= Width && Screen.Y >= 0.0 && Screen.Y <= Height;
}

bool AAshinEnemy::IsHeroInFront() const
{
	const UAshinCombatComponent* HeroCombat = Hero.Get();
	return HeroCombat && (HeroCombat->GetOwner()->GetActorLocation().X - GetActorLocation().X) * Brain.GetAttackDirection() > 0.0;
}

FAshinEnemySenses AAshinEnemy::BuildSenses() const
{
	FAshinEnemySenses Senses;
	Senses.bAssist = bAssist;
	if (const UAshinCombatComponent* HeroCombat = Hero.Get())
	{
		Senses.bHeroInZone = true;
		Senses.bOnScreen = IsOnScreen();
		Senses.HeroDirection = HeroCombat->GetOwner()->GetActorLocation().X < GetActorLocation().X ? -1 : 1;
	}
	return Senses;
}

void AAshinEnemy::PlaceOnFloor()
{
	const FVector Location = GetActorLocation();
	FHitResult Floor;
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(AshinEnemyFloor), /*bTraceComplex=*/false, this);
	if (GetWorld()->LineTraceSingleByObjectType(
			Floor,
			Location,
			Location - FVector(0.0f, 0.0f, FloorSearchDistance),
			FCollisionObjectQueryParams(ECC_WorldStatic),
			Params))
	{
		const float HalfHeight = Body->GetScaledCapsuleHalfHeight();
		SetActorLocation(FVector(Location.X, Location.Y, Floor.ImpactPoint.Z + HalfHeight + FloorClearance));
	}
	else
	{
		UE_LOG(LogAshin, Warning, TEXT("%s: no floor within %.0f cm below"), *GetName(), FloorSearchDistance);
	}
}

void AAshinEnemy::MoveCharge(float Alpha)
{
	const float PreviousX = GetActorLocation().X;
	const float Radius = Body->GetScaledCapsuleRadius();
	const float WantedX = ChargeStartX + Brain.GetAttackDirection() * Tuning.AttackDistance * Alpha;

	FVector Location = GetActorLocation();
	Location.X = FMath::Clamp(WantedX, MinX + Radius, FMath::Max(MinX + Radius, MaxX - Radius));
	SetActorLocation(Location, /*bSweep=*/true);

	UAshinCombatComponent* HeroCombat = Hero.Get();
	if (!HeroCombat || ResolvedAttackId == Brain.GetAttackId())
	{
		return;
	}
	if (AshinCombat::IsSweptContact(MakePlaneBody(*this), PreviousX, MakePlaneBody(*HeroCombat->GetOwner())))
	{
		ResolvedAttackId = Brain.GetAttackId();
		if (HeroCombat->ReceiveAttack(PreviousX))
		{
			Brain.NotifyAttackLanded();
		}
	}
}

void AAshinEnemy::AnnounceState(EAshinEnemyState PreviousState)
{
	const EAshinEnemyState NewState = Brain.GetState();
	if (NewState != PreviousState)
	{
		UE_LOG(LogAshin, Verbose, TEXT("%s: %s -> %s"), *GetName(), *UEnum::GetValueAsString(PreviousState), *UEnum::GetValueAsString(NewState));
		OnStateChanged.Broadcast(NewState);
	}
}
