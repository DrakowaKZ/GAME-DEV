#include "Combat/AshinDustWhirl.h"

#include "Components/CapsuleComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/HitResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	/** Parent of all three rings; the core hangs on another bone and stays in place. */
	const FName WhirlRingsBone(TEXT("vortex_01"));
	/** The engine cube is 100 cm. */
	constexpr float CubeSize = 100.0f;
	constexpr float StripHeight = 8.0f;
	constexpr float StripDepth = 40.0f;
	/** Lowest point of the model above the floor in the imported pose. */
	constexpr float ModelGap = 14.0f;
}

AAshinDustWhirl::AAshinDustWhirl()
{
	Tuning = FAshinEnemyTuning::DustWhirl();
	// The rig is 126 cm tall and 88 cm wide, with the core 72 cm above the floor.
	Body->InitCapsuleSize(44.0f, 63.0f);
	CardFact = TEXT("act1.card.dust_whirl");
	DefeatedHeightScale = 0.05f;
	MeshAsset = FSoftObjectPath(TEXT("/Game/Ashin/Characters/DustWhirl/Imported/SK_DustWhirl.SK_DustWhirl"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	const auto MakeBlock = [this](const TCHAR* Name)
	{
		UStaticMeshComponent* Block = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Block->SetupAttachment(Body);
		Block->SetStaticMesh(Cube.Object);
		Block->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Block->SetVisibility(false);
		return Block;
	};
	Strip = MakeBlock(TEXT("Strip"));
	Gust = MakeBlock(TEXT("Gust"));
}

void AAshinDustWhirl::BeginPlay()
{
	Super::BeginPlay();
	RingsRest = Mesh->GetBoneTransformByName(WhirlRingsBone, EBoneSpaces::ComponentSpace);
}

void AAshinDustWhirl::StartAttack()
{
	Super::StartAttack();
	GustLength = MeasureGust();
	GustReach = 0.0f;
}

void AAshinDustWhirl::UpdateAttack(float Alpha)
{
	const float NewReach = FMath::Min(Tuning.AttackDistance * Alpha, GustLength);
	if (NewReach <= GustReach)
	{
		// Stopped by an obstacle: the rest of the gust is harmless.
		return;
	}
	const float SourceX = GetActorLocation().X;
	const int32 Direction = GetBrain().GetAttackDirection();
	const float PreviousX = SourceX + Direction * GustReach;
	GustReach = NewReach;
	ResolveContact(
		{SourceX + Direction * GustReach, GetFloorZ() + GustHeight * 0.5f, GustHalfWidth, GustHeight * 0.5f}, PreviousX, SourceX);
}

void AAshinDustWhirl::UpdatePose()
{
	const FAshinEnemyBrain& State = GetBrain();
	const EAshinEnemyState Current = State.GetState();
	const bool bInAir = Current == EAshinEnemyState::Telegraph || Current == EAshinEnemyState::Attack || Current == EAshinEnemyState::Vulnerable;
	const bool bDown = Current == EAshinEnemyState::Grounded;
	const float DeltaSeconds = GetWorld()->GetDeltaSeconds();

	// The whole actor rises, so the sling aims at the place where the core is seen.
	Lift = FMath::FInterpConstantTo(Lift, bInAir ? LiftHeight : (bDown ? -ModelGap : 0.0f), DeltaSeconds, LiftSpeed);
	SetActorLocation(GetStartLocation() + FVector(0.0f, 0.0f, Lift));

	if (Current == EAshinEnemyState::Defeated)
	{
		PoseAroundFeet(0.0f, DefeatedHeightScale);
	}
	else
	{
		PoseAroundCentre(0.0f);
	}
	if (!bDown && Current != EAshinEnemyState::Defeated)
	{
		SpinDegrees = FMath::Fmod(SpinDegrees + SpinSpeed * DeltaSeconds, 360.0f);
	}
	PoseRings(Current == EAshinEnemyState::Vulnerable ? OpenRingScale : 1.0f);

	const int32 Direction = State.GetAttackDirection();
	const float X = GetActorLocation().X;
	const float Y = GetActorLocation().Y;
	const bool bPreparing = Current == EAshinEnemyState::Telegraph;
	const bool bBlowing = Current == EAshinEnemyState::Attack;
	Strip->SetVisibility(bPreparing || bBlowing);
	Gust->SetVisibility(bBlowing && GustReach < GustLength);
	if (bPreparing || bBlowing)
	{
		// Grows over the first half of the preparation, then stays still to be read.
		const float Length = bPreparing ? MeasureGust() * FMath::Min(1.0f, State.GetStateAlpha() * 2.0f) : GustLength;
		Strip->SetWorldLocation(FVector(X + Direction * Length * 0.5f, Y, GetFloorZ() + StripHeight * 0.5f));
		Strip->SetWorldScale3D(FVector(FMath::Max(Length, 1.0f), StripDepth, StripHeight) / CubeSize);
		Gust->SetWorldLocation(FVector(X + Direction * GustReach, Y, GetFloorZ() + GustHeight * 0.5f));
		Gust->SetWorldScale3D(FVector(GustHalfWidth * 2.0f, StripDepth, GustHeight) / CubeSize);
	}
}

float AAshinDustWhirl::MeasureGust() const
{
	FVector From = GetActorLocation();
	From.Z = GetFloorZ() + GustHeight * 0.5f;
	const FVector To = From + FVector::XAxisVector * (GetBrain().GetAttackDirection() * Tuning.AttackDistance);
	FHitResult Obstacle;
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(AshinWhirlGust), /*bTraceComplex=*/false, this);
	const bool bBlocked = GetWorld()->LineTraceSingleByObjectType(Obstacle, From, To, FCollisionObjectQueryParams(ECC_WorldStatic), Params);
	// The front stops at the face of the obstacle and does not reach through a thin one.
	return bBlocked ? FMath::Max(0.0f, Obstacle.Distance - GustHalfWidth) : Tuning.AttackDistance;
}

float AAshinDustWhirl::GetFloorZ() const
{
	return GetStartLocation().Z - Body->GetScaledCapsuleHalfHeight();
}

void AAshinDustWhirl::PoseRings(float Scale)
{
	if (!Mesh->GetSkinnedAsset())
	{
		return;
	}
	FTransform Rings = RingsRest;
	Rings.SetRotation(FQuat(FVector::ZAxisVector, FMath::DegreesToRadians(SpinDegrees)) * RingsRest.GetRotation());
	Rings.SetScale3D(RingsRest.GetScale3D() * Scale);
	Mesh->SetBoneTransformByName(WhirlRingsBone, Rings, EBoneSpaces::ComponentSpace);
}
