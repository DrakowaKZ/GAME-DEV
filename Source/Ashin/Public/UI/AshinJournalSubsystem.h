#pragma once

#include "CoreMinimal.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "UI/AshinCardCatalog.h"
#include "UI/AshinMenuPage.h"
#include "AshinJournalSubsystem.generated.h"

/**
 * The book of routes: sections, opened cards, questions and sources. It only reads progress, so
 * whoever adds the fact of a card opens the card.
 * Spec: section 4, "Взгляд вперёд, экран и журнал".
 */
UCLASS()
class ASHIN_API UAshinJournalSubsystem : public ULocalPlayerSubsystem
{
	GENERATED_BODY()

public:
	/** For the journal button: opens the book over the game, or closes it. Does nothing over another page. */
	UFUNCTION(BlueprintCallable, Category = "Ashin|UI")
	void ToggleJournal();

	/** Opens the book from another page; leaving its first page calls Return. */
	void OpenFrom(TFunction<void()> Return);

	/** Page with the opened entries of a section. */
	void ShowSection(const FString& Section, int32 FocusedItem = 0);

	/** Shows the cards that introduce an act, one by one, and opens them in the book. Skips the open ones. */
	void ShowIntro(const FString& Act);

	/** Short view of a card. */
	void ShowCard(const FString& Fact);

private:
	void ShowSections(int32 FocusedItem);
	void ShowSources(int32 FocusedItem);
	void ShowDetails(const FAshinCard& Card);
	void ShowQuestion(const FAshinCard& Card);
	void ShowAnswer(const FAshinCard& Card, bool bRight);
	void ShowSource(const FAshinCard& Card, int32 SourceItem);

	/** Page of a card with its title and category. */
	FAshinMenuContent CardPage(const FAshinCard& Card, const FString& Body) const;
	static FAshinMenuItem BackItem(const TFunction<void()>& Back);
	TArray<FAshinCard> OpenedCards(TFunctionRef<bool(const FAshinCard&)> Filter);
	const TArray<FAshinCard>& GetCards();

	/** Shows a page and returns it, or null without a player. */
	UAshinMenuPage* ShowPage(FAshinMenuContent Content, int32 FocusedItem);

	/** Shows a page of the book: the journal button closes it. */
	void Open(FAshinMenuContent Content, int32 FocusedItem = 0);
	bool IsOpened(const FAshinCard& Card) const;

	/** Lets the journal button close the book from this page, whatever key it is. */
	void AddToBook(UAshinPage& Page);
	void CloseJournal();

	/** Read once, when the book is first opened. */
	TArray<FAshinCard> Cards;

	/** Where the first page leads back to. */
	TFunction<void()> ReturnTo;

	/** Page of the book on the screen. */
	TWeakObjectPtr<const UAshinPage> JournalPage;
};
