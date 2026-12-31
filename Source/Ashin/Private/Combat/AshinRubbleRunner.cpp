#include "Combat/AshinRubbleRunner.h"

#include "Components/CapsuleComponent.h"

AAshinRubbleRunner::AAshinRubbleRunner()
{
	// The rig is 66 cm tall and about 76 cm long.
	Body->InitCapsuleSize(33.0f, 33.0f);
	CardFact = TEXT("act1.card.rubble_runner");
	MeshAsset = FSoftObjectPath(TEXT("/Game/Ashin/Characters/RubbleRunner/Imported/SK_RubbleRunner.SK_RubbleRunner"));
}

void AAshinRubbleRunner::UpdatePose()
{
	const FAshinEnemyBrain& State = GetBrain();
	switch (State.GetState())
	{
	case EAshinEnemyState::Telegraph:
		// Reaches the full lean at half of the preparation, then holds still.
		PoseAroundCentre(LeanBackDegrees * FMath::Min(1.0f, State.GetStateAlpha() * 2.0f));
		break;
	case EAshinEnemyState::Attack:
		PoseAroundCentre(-FMath::RadiansToDegrees(GetChargeTravel() / Body->GetScaledCapsuleRadius()));
		break;
	case EAshinEnemyState::Defeated:
		PoseAroundFeet(0.0f, DefeatedHeightScale);
		break;
	default:
		PoseAroundCentre(0.0f);
		break;
	}
}
