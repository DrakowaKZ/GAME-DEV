#include "Combat/AshinFlintSentinel.h"

#include "Components/CapsuleComponent.h"
#include "Components/PoseableMeshComponent.h"

namespace
{
	const FName SentinelPlateBone(TEXT("plate_pivot"));
}

AAshinFlintSentinel::AAshinFlintSentinel()
{
	Tuning = FAshinEnemyTuning::FlintSentinel();
	// The rig is 180 cm tall; the plate reaches 41 cm in front of the centre.
	Body->InitCapsuleSize(45.0f, 90.0f);
	CardFact = TEXT("act1.card.flint_sentinel");
	MeshAsset = FSoftObjectPath(TEXT("/Game/Ashin/Characters/FlintSentinel/Imported/SK_FlintSentinel.SK_FlintSentinel"));
}

void AAshinFlintSentinel::BeginPlay()
{
	Super::BeginPlay();
	PlateRest = Mesh->GetBoneTransformByName(SentinelPlateBone, EBoneSpaces::ComponentSpace);
}

void AAshinFlintSentinel::UpdatePose()
{
	const FAshinEnemyBrain& State = GetBrain();
	const float Alpha = State.GetStateAlpha();
	switch (State.GetState())
	{
	case EAshinEnemyState::Telegraph:
		// Fully turned before the signal, so the two movements read as separate.
		PoseAroundFeet(0.0f);
		PosePlate(FMath::Min(1.0f, Alpha / SignalAlpha), FMath::Clamp((Alpha - SignalAlpha) / SignalRampAlpha, 0.0f, 1.0f));
		break;
	case EAshinEnemyState::Attack:
		PoseAroundFeet(-LungeLeanDegrees);
		PosePlate(1.0f, 1.0f);
		break;
	case EAshinEnemyState::Vulnerable:
		PoseAroundFeet(-OpenLeanDegrees);
		PosePlate(0.0f, 0.0f);
		break;
	case EAshinEnemyState::Defeated:
		PoseAroundFeet(0.0f, DefeatedHeightScale);
		PosePlate(0.0f, 0.0f);
		break;
	default:
		PoseAroundFeet(0.0f);
		PosePlate(0.0f, 0.0f);
		break;
	}
}

void AAshinFlintSentinel::PosePlate(float Turned, float Forward)
{
	if (!Mesh->GetSkinnedAsset())
	{
		return;
	}
	// The camera looks from +Y, so the plate always swings to that side, whichever way the enemy faces.
	const FQuat Turn(FVector::ZAxisVector, FMath::DegreesToRadians(90.0f * Turned * GetBrain().GetAttackDirection()));
	FTransform Plate = PlateRest;
	Plate.SetRotation(Turn * PlateRest.GetRotation());
	Plate.AddToTranslation(FVector(PlateReach * Forward, 0.0f, 0.0f));
	Mesh->SetBoneTransformByName(SentinelPlateBone, Plate, EBoneSpaces::ComponentSpace);
}
