#include "Combat/AshinRubbleRunner.h"

#include "Components/CapsuleComponent.h"

AAshinRubbleRunner::AAshinRubbleRunner()
{
	// The rig is 66 cm tall and about 76 cm long.
	Body->InitCapsuleSize(33.0f, 33.0f);
	MeshAsset = FSoftObjectPath(TEXT("/Game/Ashin/Characters/RubbleRunner/Imported/SK_RubbleRunner.SK_RubbleRunner"));
}

void AAshinRubbleRunner::UpdatePose()
{
	const FAshinEnemyBrain& State = GetBrain();
	float Pitch = 0.0f;
	float HeightScale = 1.0f;

	switch (State.GetState())
	{
	case EAshinEnemyState::Telegraph:
		// Reaches the full lean at half of the preparation, then holds still.
		Pitch = LeanBackDegrees * FMath::Min(1.0f, State.GetStateAlpha() * 2.0f);
		break;
	case EAshinEnemyState::Attack:
		Pitch = -FMath::RadiansToDegrees(GetChargeTravel() / Body->GetScaledCapsuleRadius());
		break;
	case EAshinEnemyState::Defeated:
		HeightScale = DefeatedHeightScale;
		break;
	default:
		break;
	}

	const float Yaw = State.GetAttackDirection() < 0 ? 180.0f : 0.0f;
	Pose->SetRelativeRotation(FRotator(Pitch, Yaw, 0.0f));
	// Scaling around the centre would lift the pile, so the pose moves down by the lost half height.
	Pose->SetRelativeScale3D(FVector(1.0f, 1.0f, HeightScale));
	Pose->SetRelativeLocation(FVector(0.0f, 0.0f, (HeightScale - 1.0f) * Body->GetScaledCapsuleHalfHeight()));
}
