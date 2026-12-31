#include "UI/AshinCardCatalog.h"

#include "AshinLog.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/Csv/CsvParser.h"

namespace AshinCardFiles
{
	using FRecord = TMap<FString, FString>;

	/** Rows by column name. The first row names the columns. */
	TArray<FRecord> ReadTable(const FString& Csv)
	{
		TArray<FRecord> Records;
		const FCsvParser Parser(Csv);
		const FCsvParser::FRows& Rows = Parser.GetRows();
		for (int32 Row = 1; Row < Rows.Num(); ++Row)
		{
			FRecord Record;
			for (int32 Column = 0; Column < FMath::Min(Rows[0].Num(), Rows[Row].Num()); ++Column)
			{
				Record.Add(Rows[0][Column], Rows[Row][Column]);
			}
			if (!Record.FindRef(TEXT("Fact")).IsEmpty())
			{
				Records.Add(MoveTemp(Record));
			}
		}
		return Records;
	}
}

FString FAshinCard::GetMapAct() const
{
	FString Act = Fact;
	return Act.RemoveFromEnd(TEXT(".map")) ? Act : FString();
}

TArray<FAshinCard> AshinCardCatalog::Build(const FString& ListCsv, const FString& TextsCsv)
{
	TMap<FString, AshinCardFiles::FRecord> Texts;
	for (AshinCardFiles::FRecord& Record : AshinCardFiles::ReadTable(TextsCsv))
	{
		const FString Fact = Record.FindRef(TEXT("Fact"));
		Texts.Add(Fact, MoveTemp(Record));
	}

	TArray<FAshinCard> Cards;
	for (const AshinCardFiles::FRecord& Record : AshinCardFiles::ReadTable(ListCsv))
	{
		FAshinCard& Card = Cards.AddDefaulted_GetRef();
		Card.Fact = Record.FindRef(TEXT("Fact"));
		Card.Section = Record.FindRef(TEXT("Section"));
		Card.Category = Record.FindRef(TEXT("Category"));
		Card.Voice = Record.FindRef(TEXT("Voice"));
		Card.Intro = Record.FindRef(TEXT("Intro"));
		if (const AshinCardFiles::FRecord* Text = Texts.Find(Card.Fact))
		{
			Card.Short = Text->FindRef(TEXT("Short"));
			Card.Long = Text->FindRef(TEXT("Long"));
			Card.Place = Text->FindRef(TEXT("Place"));
			Card.Era = Text->FindRef(TEXT("Era"));
			Card.Question = Text->FindRef(TEXT("Question"));
			Text->FindRef(TEXT("Answers")).ParseIntoArray(Card.Answers, TEXT("|"));
			// Editors count from 1.
			Card.RightAnswer = FCString::Atoi(*Text->FindRef(TEXT("Right"))) - 1;
			Card.Hint = Text->FindRef(TEXT("Hint"));
			Card.Source = Text->FindRef(TEXT("Source"));
			Card.Url = Text->FindRef(TEXT("Url"));
		}
	}
	return Cards;
}

TArray<FAshinCard> AshinCardCatalog::Load()
{
	const FString Folder = FPaths::ProjectContentDir() / TEXT("Ashin/Journal");
	FString List;
	if (!FFileHelper::LoadFileToString(List, *(Folder / TEXT("Cards.csv"))))
	{
		UE_LOG(LogAshin, Error, TEXT("Cards.csv is missing: the book of routes is empty."));
	}
	FString Texts;
	if (!FFileHelper::LoadFileToString(Texts, *(Folder / TEXT("CardTexts.csv"))))
	{
		UE_LOG(LogAshin, Warning, TEXT("CardTexts.csv is missing: cards have titles only."));
	}
	return Build(List, Texts);
}
