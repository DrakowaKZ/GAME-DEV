#include "UI/AshinJournalSubsystem.h"

#include "Core/Progress/AshinProgressSubsystem.h"
#include "Core/Save/AshinSaveSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformProcess.h"
#include "InputAction.h"
#include "Player/AshinInputSubsystem.h"
#include "UI/AshinUiSubsystem.h"
#include "UI/AshinUiText.h"

namespace AshinJournal
{
	const TCHAR* const Sections[] = { TEXT("route"), TEXT("evidence"), TEXT("legends"), TEXT("discoveries"), TEXT("creatures") };
	constexpr int32 SectionCount = UE_ARRAY_COUNT(Sections);

	FText SectionTitle(const FString& Section)
	{
		return AshinUiText::Get(TEXT("journal.section.") + Section);
	}

	/** Invalid for a fact without a tag. */
	FGameplayTag Tag(const FAshinCard& Card)
	{
		return FGameplayTag::RequestGameplayTag(FName(*Card.Fact), /*ErrorIfNotFound=*/false);
	}

	FText CardTitle(const FAshinCard& Card)
	{
		return AshinUiText::Get(TEXT("card.") + Card.Fact);
	}

	/** Adds "Место: ..." to a text. Empty values add nothing. */
	void AddLine(FString& Body, const TCHAR* Key, const FString& Value)
	{
		if (!Value.IsEmpty())
		{
			Body += (Body.IsEmpty() ? TEXT("") : TEXT("\n")) + FText::Format(AshinUiText::Get(Key), FText::FromString(Value)).ToString();
		}
	}
}

void UAshinJournalSubsystem::ToggleJournal()
{
	const UAshinPage* Page = GetLocalPlayer()->GetSubsystem<UAshinUiSubsystem>()->GetPage();
	if (!Page)
	{
		OpenFrom([this] { CloseJournal(); });
	}
	else if (Page == JournalPage.Get())
	{
		CloseJournal();
	}
}

void UAshinJournalSubsystem::OpenFrom(TFunction<void()> Return)
{
	ReturnTo = MoveTemp(Return);
	ShowSections(0);
}

void UAshinJournalSubsystem::ShowSections(int32 FocusedItem)
{
	FAshinMenuContent Page;
	Page.Title = AshinUiText::Get(TEXT("journal.title"));
	for (const TCHAR* Section : AshinJournal::Sections)
	{
		Page.Items.Add({ AshinJournal::SectionTitle(Section), [this, Name = FString(Section)] { ShowSection(Name); } });
	}
	Page.Items.Add({ AshinJournal::SectionTitle(TEXT("sources")), [this] { ShowSources(0); } });
	Page.Back = [this]
	{
		// Copied: opening the book again would replace it.
		const TFunction<void()> Return = ReturnTo;
		if (Return)
		{
			Return();
		}
		else
		{
			CloseJournal();
		}
	};
	Page.Items.Add(BackItem(Page.Back));
	Open(MoveTemp(Page), FocusedItem);
}

void UAshinJournalSubsystem::ShowSection(const FString& Section, int32 FocusedItem)
{
	FAshinMenuContent Page;
	Page.Title = AshinJournal::SectionTitle(Section);
	for (const FAshinCard& Card : OpenedCards([&Section](const FAshinCard& Each) { return Each.Section == Section; }))
	{
		const int32 Item = Page.Items.Num();
		if (const FString Act = Card.GetMapAct(); !Act.IsEmpty())
		{
			Page.Items.Add({ AshinJournal::CardTitle(Card), [this, Act, Section, Item]
			{
				UAshinUiSubsystem* Ui = GetLocalPlayer()->GetSubsystem<UAshinUiSubsystem>();
				if (UAshinPage* Map = Ui->OpenBookMap(Act, [this, Section, Item] { ShowSection(Section, Item); }))
				{
					AddToBook(*Map);
				}
			} });
		}
		else
		{
			Page.Items.Add({ AshinJournal::CardTitle(Card), [this, Fact = Card.Fact] { ShowCard(Fact); } });
		}
	}
	if (Page.Items.IsEmpty())
	{
		Page.Body = AshinUiText::Get(TEXT("journal.empty"));
	}
	int32 Place = 0;
	while (Place < AshinJournal::SectionCount && Section != AshinJournal::Sections[Place])
	{
		++Place;
	}
	Page.Back = [this, Place] { ShowSections(Place); };
	Page.Items.Add(BackItem(Page.Back));
	Open(MoveTemp(Page), FocusedItem);
}

void UAshinJournalSubsystem::ShowIntro(const FString& Act)
{
	const FAshinCard* Next = GetCards().FindByPredicate([this, &Act](const FAshinCard& Card)
	{
		return Card.Intro == Act && !Card.Short.IsEmpty() && AshinJournal::Tag(Card).IsValid() && !IsOpened(Card);
	});
	UAshinUiSubsystem* Ui = GetLocalPlayer()->GetSubsystem<UAshinUiSubsystem>();
	if (!Next)
	{
		Ui->ClosePage();
		return;
	}
	FAshinMenuContent Content = CardPage(*Next, Next->Short);
	Content.Items.Add({ AshinUiText::Get(TEXT("common.next")), [this, Act] { ShowIntro(Act); } });
	if (ShowPage(MoveTemp(Content), 0))
	{
		// In the book from now on, even if the player quits here.
		UGameInstance::GetSubsystem<UAshinProgressSubsystem>(GetLocalPlayer()->GetGameInstance())->AddFact(AshinJournal::Tag(*Next));
		Ui->SpeakOnPage(FName(*Next->Voice));
	}
}

void UAshinJournalSubsystem::ShowCard(const FString& Fact)
{
	const FAshinCard* Found = GetCards().FindByPredicate([&Fact](const FAshinCard& Each) { return Each.Fact == Fact; });
	if (!Found)
	{
		return;
	}
	const FAshinCard Card = *Found;
	FAshinMenuContent Page = CardPage(Card, Card.Short.IsEmpty() ? AshinUiText::Get(TEXT("journal.no_text")).ToString() : Card.Short);
	if (!Card.Long.IsEmpty() || !Card.Place.IsEmpty() || !Card.Era.IsEmpty() || !Card.Source.IsEmpty())
	{
		Page.Items.Add({ AshinUiText::Get(TEXT("journal.more")), [this, Card] { ShowDetails(Card); } });
	}
	UAshinUiSubsystem* Ui = GetLocalPlayer()->GetSubsystem<UAshinUiSubsystem>();
	if (const FName Line(*Card.Voice); Ui->CanSpeak(Line))
	{
		Page.Items.Add({ AshinUiText::Get(TEXT("journal.listen")), [Ui, Line] { Ui->SpeakOnPage(Line); } });
	}
	if (Card.HasQuestion())
	{
		Page.Items.Add({ AshinUiText::Get(TEXT("journal.question")), [this, Card] { ShowQuestion(Card); } });
	}
	const int32 Item = OpenedCards([&Card](const FAshinCard& Each) { return Each.Section == Card.Section; })
		.IndexOfByPredicate([&Card](const FAshinCard& Each) { return Each.Fact == Card.Fact; });
	Page.Back = [this, Section = Card.Section, Item] { ShowSection(Section, Item); };
	Page.Items.Add(BackItem(Page.Back));
	Open(MoveTemp(Page));
}

void UAshinJournalSubsystem::ShowDetails(const FAshinCard& Card)
{
	FString Body = Card.Long;
	AshinJournal::AddLine(Body, TEXT("journal.place"), Card.Place);
	AshinJournal::AddLine(Body, TEXT("journal.era"), Card.Era);
	AshinJournal::AddLine(Body, TEXT("journal.source"), Card.Source);
	FAshinMenuContent Page = CardPage(Card, Body);
	Page.Back = [this, Fact = Card.Fact] { ShowCard(Fact); };
	Page.Items.Add(BackItem(Page.Back));
	Open(MoveTemp(Page));
}

void UAshinJournalSubsystem::ShowQuestion(const FAshinCard& Card)
{
	FAshinMenuContent Page = CardPage(Card, Card.Question);
	for (int32 Index = 0; Index < Card.Answers.Num(); ++Index)
	{
		Page.Items.Add({ FText::FromString(Card.Answers[Index]), [this, Card, bRight = Index == Card.RightAnswer] { ShowAnswer(Card, bRight); } });
	}
	Page.Back = [this, Fact = Card.Fact] { ShowCard(Fact); };
	Page.Items.Add(BackItem(Page.Back));
	Open(MoveTemp(Page));
}

void UAshinJournalSubsystem::ShowAnswer(const FAshinCard& Card, bool bRight)
{
	FString Body = AshinUiText::Get(bRight ? TEXT("journal.right") : TEXT("journal.wrong")).ToString();
	Body += TEXT(" ") + (bRight ? Card.Short : Card.Hint);
	FAshinMenuContent Page = CardPage(Card, Body);
	if (!bRight)
	{
		Page.Items.Add({ AshinUiText::Get(TEXT("journal.retry")), [this, Card] { ShowQuestion(Card); } });
	}
	Page.Back = [this, Fact = Card.Fact] { ShowCard(Fact); };
	Page.Items.Add(BackItem(Page.Back));
	Open(MoveTemp(Page));
}

void UAshinJournalSubsystem::ShowSources(int32 FocusedItem)
{
	FAshinMenuContent Page;
	Page.Title = AshinJournal::SectionTitle(TEXT("sources"));
	for (const FAshinCard& Card : OpenedCards([](const FAshinCard& Each) { return !Each.Source.IsEmpty(); }))
	{
		const int32 Item = Page.Items.Num();
		Page.Items.Add({ AshinJournal::CardTitle(Card), [this, Card, Item] { ShowSource(Card, Item); } });
	}
	if (Page.Items.IsEmpty())
	{
		Page.Body = AshinUiText::Get(TEXT("journal.empty"));
	}
	Page.Back = [this] { ShowSections(AshinJournal::SectionCount); };
	Page.Items.Add(BackItem(Page.Back));
	Open(MoveTemp(Page), FocusedItem);
}

void UAshinJournalSubsystem::ShowSource(const FAshinCard& Card, int32 SourceItem)
{
	FString Body = Card.Source;
	if (!Card.Url.IsEmpty())
	{
		// The address is on the screen before the button opens it.
		Body += TEXT("\n") + Card.Url;
	}
	FAshinMenuContent Page = CardPage(Card, Body);
	Page.Back = [this, SourceItem] { ShowSources(SourceItem); };
	Page.Items.Add(BackItem(Page.Back));
	if (Card.Url.StartsWith(TEXT("https://")))
	{
		Page.Items.Add({ AshinUiText::Get(TEXT("journal.open_link")), [Url = Card.Url] { FPlatformProcess::LaunchURL(*Url, nullptr, nullptr); } });
	}
	Open(MoveTemp(Page));
}

FAshinMenuContent UAshinJournalSubsystem::CardPage(const FAshinCard& Card, const FString& Body) const
{
	FAshinMenuContent Page;
	Page.Title = AshinJournal::CardTitle(Card);
	Page.Note = Card.Category.IsEmpty() ? FText::GetEmpty() : AshinUiText::Get(TEXT("category.") + Card.Category);
	Page.Body = FText::FromString(Body);
	return Page;
}

FAshinMenuItem UAshinJournalSubsystem::BackItem(const TFunction<void()>& Back)
{
	return { AshinUiText::Get(TEXT("common.back")), Back };
}

TArray<FAshinCard> UAshinJournalSubsystem::OpenedCards(TFunctionRef<bool(const FAshinCard&)> Filter)
{
	return GetCards().FilterByPredicate([this, &Filter](const FAshinCard& Card) { return IsOpened(Card) && Filter(Card); });
}

bool UAshinJournalSubsystem::IsOpened(const FAshinCard& Card) const
{
	const FGameplayTag Fact = AshinJournal::Tag(Card);
	return Fact.IsValid() && UGameInstance::GetSubsystem<UAshinSaveSubsystem>(GetLocalPlayer()->GetGameInstance())->IsCardOpen(Fact);
}

const TArray<FAshinCard>& UAshinJournalSubsystem::GetCards()
{
	if (Cards.IsEmpty())
	{
		Cards = AshinCardCatalog::Load();
	}
	return Cards;
}

UAshinMenuPage* UAshinJournalSubsystem::ShowPage(FAshinMenuContent Content, int32 FocusedItem)
{
	APlayerController* Player = GetLocalPlayer()->GetPlayerController(nullptr);
	if (!Player)
	{
		return nullptr;
	}
	UAshinMenuPage* Page = CreateWidget<UAshinMenuPage>(Player, UAshinMenuPage::StaticClass());
	Page->Setup(MoveTemp(Content), FocusedItem);
	GetLocalPlayer()->GetSubsystem<UAshinUiSubsystem>()->OpenPage(Page);
	return Page;
}

void UAshinJournalSubsystem::Open(FAshinMenuContent Content, int32 FocusedItem)
{
	if (UAshinMenuPage* Page = ShowPage(MoveTemp(Content), FocusedItem))
	{
		AddToBook(*Page);
	}
}

void UAshinJournalSubsystem::AddToBook(UAshinPage& Page)
{
	JournalPage = &Page;
	const UAshinInputSubsystem* Input = GetLocalPlayer()->GetSubsystem<UAshinInputSubsystem>();
	const UEnhancedInputLocalPlayerSubsystem* Keys = GetLocalPlayer()->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();
	if (Input && Keys)
	{
		Page.SetCloseKeys(Keys->QueryKeysMappedToAction(Input->GetActions()->Journal.Get()), [this] { CloseJournal(); });
	}
}

void UAshinJournalSubsystem::CloseJournal()
{
	JournalPage.Reset();
	GetLocalPlayer()->GetSubsystem<UAshinUiSubsystem>()->ClosePage();
}
