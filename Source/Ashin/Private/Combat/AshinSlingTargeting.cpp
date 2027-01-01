#include "Combat/AshinSlingTargeting.h"

int32 AshinCombat::PickSlingTarget(const TArray<FAshinSlingCandidate>& Candidates, float HeroX, float HeroZ, int32 Facing, float Range)
{
	int32 Best = INDEX_NONE;
	float BestDistanceSquared = FMath::Square(Range);
	for (int32 Index = 0; Index < Candidates.Num(); ++Index)
	{
		const FAshinSlingCandidate& Candidate = Candidates[Index];
		const float AlongX = Candidate.X - HeroX;
		const float DistanceSquared = FMath::Square(AlongX) + FMath::Square(Candidate.Z - HeroZ);
		// The first one may lie exactly at the range; later ones must be strictly nearer, so a tie keeps the order.
		const bool bNearer = Best == INDEX_NONE ? DistanceSquared <= BestDistanceSquared : DistanceSquared < BestDistanceSquared;
		if (Candidate.bVisible && AlongX * Facing > 0.0f && bNearer)
		{
			Best = Index;
			BestDistanceSquared = DistanceSquared;
		}
	}
	return Best;
}
