#pragma once

#include "CoreMinimal.h"

/** One entry of the book of routes. */
struct ASHIN_API FAshinCard
{
	/** Progress fact that opens the entry: act1.card.bumyn, act1.item.staff. Also the key of its title. */
	FString Fact;

	/** route, evidence, legends, discoveries or creatures. */
	FString Section;

	/** evidence, legend or fiction; empty for maps. */
	FString Category;

	/** Row of the voice table that reads the short text. May be empty. */
	FString Voice;

	/** Act that shows this card before its first scene, such as act1. Empty for the others. */
	FString Intro;

	FString Short;
	FString Long;
	FString Place;
	FString Era;
	FString Question;
	TArray<FString> Answers;

	/** Place of the right answer in Answers, or INDEX_NONE. */
	int32 RightAnswer = INDEX_NONE;

	/** Shown after a wrong answer. */
	FString Hint;
	FString Source;
	FString Url;

	/** act1 for the map of act I, empty for cards. */
	FString GetMapAct() const;

	bool HasQuestion() const { return !Question.IsEmpty() && Answers.IsValidIndex(RightAnswer); }
};

/**
 * Entries come from Content/Ashin/Journal: Cards.csv lists them, CardTexts.csv holds their texts.
 * The texts are not in the open repository, so a card may have none.
 */
namespace AshinCardCatalog
{
	/** Builds the entries in the order of the list. */
	ASHIN_API TArray<FAshinCard> Build(const FString& ListCsv, const FString& TextsCsv);

	/** Reads both files. */
	ASHIN_API TArray<FAshinCard> Load();
}
