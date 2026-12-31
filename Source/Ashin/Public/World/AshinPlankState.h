#pragma once

#include "CoreMinimal.h"

/** Where the bridge section of scene I.03 is. */
enum class EAshinPlankPlace : uint8
{
	/** On the dry shore, where Ashin finds it. */
	Stored,
	Carried,
	/** At a place where the gap stays too wide. Can still be changed. */
	Wrong,
	/** At the shoal. Final and saved. */
	Correct
};

/** Rules of moving the section, separate from the actors so that they are tested without a level. */
class ASHIN_API FAshinPlankState
{
public:
	EAshinPlankPlace GetPlace() const { return Place; }

	/** Picks the section up from the shore. Returns false anywhere else. */
	bool Take();

	/** The section must have been taken from the shore, and the correct place is final. */
	bool CanPlaceAt(EAshinPlankPlace Target) const;
	bool PlaceAt(EAshinPlankPlace Target);

	/** State after loading: only the solved crossing is saved. */
	void Restore(bool bSolved);

private:
	EAshinPlankPlace Place = EAshinPlankPlace::Stored;
};
