#include "Core/Save/AshinCampaignSave.h"
#include "Core/Save/AshinSaveSubsystem.h"
#include "GameplayTagContainer.h"
#include "InputCoreTypes.h"
#include "Misc/AutomationTest.h"
#include "Player/AshinKeyBindings.h"
#include "UI/AshinCardCatalog.h"
#include "UI/AshinCombatHud.h"
#include "UI/AshinInputPrompt.h"
#include "UI/AshinMenuSubsystem.h"
#include "UI/AshinUiSettings.h"
#include "UI/AshinUiSubsystem.h"
#include "UI/AshinUiText.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace AshinUiTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinUiMapTest, "Ashin.UI.MapIsShownOncePerSession", AshinUiTest::Flags)

bool FAshinUiMapTest::RunTest(const FString& Parameters)
{
	const FString Act = TEXT("act1");
	FAshinCampaignRecord Record;
	TestTrue(TEXT("first entry"), UAshinUiSubsystem::NeedsMap(Record.Campaign, Act));

	Record.Campaign.AddFact(UAshinUiSubsystem::MapFact(Act));
	TestFalse(TEXT("continue from the middle of the act"), UAshinUiSubsystem::NeedsMap(Record.Campaign, Act));

	Record.BeginReplay(Act);
	TestTrue(TEXT("replay shows the map again"), UAshinUiSubsystem::NeedsMap(Record.Replay, Act));
	TestFalse(TEXT("unknown act has no map"), UAshinUiSubsystem::NeedsMap(Record.Campaign, TEXT("act9")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinUiTextTest, "Ashin.UI.Act1MapHasAllTexts", AshinUiTest::Flags)

bool FAshinUiTextTest::RunTest(const FString& Parameters)
{
	for (const TCHAR* Key : { TEXT("act1.map.title"), TEXT("act1.map.place"), TEXT("act1.map.time"), TEXT("act1.map.marker"), TEXT("common.start_act"), TEXT("common.back") })
	{
		TestTrue(Key, AshinUiText::Has(Key));
	}
	TestFalse(TEXT("missing key is noticed"), AshinUiText::Has(TEXT("no.such.key")));
	TestEqual(TEXT("Russian text is read as UTF-8"), AshinUiText::Get(TEXT("common.back")).ToString(), FString(TEXT("\u041D\u0430\u0437\u0430\u0434")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinUiPromptTest, "Ashin.UI.PromptFollowsDevice", AshinUiTest::Flags)

bool FAshinUiPromptTest::RunTest(const FString& Parameters)
{
	const TArray<FKey> Sling = { EKeys::R, EKeys::Gamepad_RightTrigger };
	TestEqual(TEXT("keyboard"), AshinInputPrompt::KeyLabel(AshinInputPrompt::ChooseKey(Sling, false)).ToString(), FString(TEXT("R")));
	TestEqual(TEXT("gamepad"), AshinInputPrompt::KeyLabel(AshinInputPrompt::ChooseKey(Sling, true)).ToString(), FString(TEXT("RT")));

	const TArray<FKey> Reassigned = { EKeys::G, EKeys::Gamepad_RightTrigger };
	TestEqual(TEXT("reassigned key"), AshinInputPrompt::KeyLabel(AshinInputPrompt::ChooseKey(Reassigned, false)).ToString(), FString(TEXT("G")));
	TestFalse(TEXT("no key on this device"), AshinInputPrompt::ChooseKey({ EKeys::R }, true).IsValid());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinUiTextScaleTest, "Ashin.UI.TextScaleStaysInRange", AshinUiTest::Flags)

bool FAshinUiTextScaleTest::RunTest(const FString& Parameters)
{
	UAshinUiSettings* Settings = NewObject<UAshinUiSettings>();
	Settings->SetTextScale(3.0f);
	TestEqual(TEXT("largest"), Settings->GetTextScale(), 1.5f);
	Settings->SetTextScale(0.2f);
	TestEqual(TEXT("smallest"), Settings->GetTextScale(), 1.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinUiTextStepTest, "Ashin.UI.TextSizeButtonGoesRound", AshinUiTest::Flags)

bool FAshinUiTextStepTest::RunTest(const FString& Parameters)
{
	UAshinUiSettings* Settings = NewObject<UAshinUiSettings>();
	Settings->SetTextScale(1.0f);
	for (const float Expected : { 1.25f, 1.5f, 1.0f })
	{
		Settings->StepTextScale();
		TestEqual(TEXT("next size"), Settings->GetTextScale(), Expected);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinUiLevelTest, "Ashin.UI.SceneOpensItsLevel", AshinUiTest::Flags)

bool FAshinUiLevelTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("scene of a record"), UAshinMenuSubsystem::LevelForScene(TEXT("act1.scene03")), FString(TEXT("/Game/Ashin/Maps/Act1/L_Act1_03")));
	TestEqual(TEXT("new game"), UAshinMenuSubsystem::LevelForScene(FString()), FString(TEXT("/Game/Ashin/Maps/Act1/L_Act1_01")));
	TestTrue(TEXT("not a scene"), UAshinMenuSubsystem::LevelForScene(TEXT("act1.cp2")).IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinUiSlotLabelTest, "Ashin.UI.SlotLabelTellsState", AshinUiTest::Flags)

bool FAshinUiSlotLabelTest::RunTest(const FString& Parameters)
{
	TSet<FString> Labels;
	for (const EAshinSlotState State : { EAshinSlotState::Empty, EAshinSlotState::Ready, EAshinSlotState::Recovered, EAshinSlotState::Unreadable, EAshinSlotState::NewerFormat })
	{
		FAshinSlotInfo Info;
		Info.State = State;
		Info.SavedAt = FDateTime(2026, 12, 31, 9, 10);
		const FString Label = UAshinMenuSubsystem::SlotLabel(2, Info).ToString();
		TestTrue(TEXT("slot number"), Label.Contains(TEXT("2")));
		TestFalse(TEXT("no raw key or empty place"), Label.Contains(TEXT("slot.")) || Label.Contains(TEXT("{")));
		Labels.Add(Label);
	}
	TestEqual(TEXT("every state reads differently"), Labels.Num(), 5);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinUiHealthMarkTest, "Ashin.UI.HealthMarksFollowHits", AshinUiTest::Flags)

bool FAshinUiHealthMarkTest::RunTest(const FString& Parameters)
{
	using EMark = EAshinHealthMark;
	const auto Check = [this](const TCHAR* What, int32 Current, int32 Previous, bool bFresh, const TArray<EMark>& Expected)
	{
		for (int32 Division = 0; Division < Expected.Num(); ++Division)
		{
			TestTrue(What, UAshinCombatHud::MarkFor(Division, Current, Previous, bFresh) == Expected[Division]);
		}
	};
	Check(TEXT("whole"), 4, 4, false, { EMark::Full, EMark::Full, EMark::Full, EMark::Full });
	Check(TEXT("just hit"), 3, 4, true, { EMark::Full, EMark::Full, EMark::Full, EMark::JustLost });
	Check(TEXT("a moment later"), 3, 4, false, { EMark::Full, EMark::Full, EMark::Full, EMark::Empty });
	Check(TEXT("second hit"), 2, 3, true, { EMark::Full, EMark::Full, EMark::JustLost, EMark::Empty });
	Check(TEXT("defeated"), 0, 1, true, { EMark::JustLost, EMark::Empty, EMark::Empty, EMark::Empty });
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinUiCardParseTest, "Ashin.UI.CardsJoinListAndTexts", AshinUiTest::Flags)

bool FAshinUiCardParseTest::RunTest(const FString& Parameters)
{
	const FString List = TEXT("Fact,Section,Category\nact1.map,route,\nact1.card.a,legends,legend\nact1.card.b,evidence,evidence\n");
	const FString Texts = TEXT("Fact,Short,Question,Answers,Right\nact1.card.a,\"One, two.\",Who?,X|Y|Z,2\n");
	const TArray<FAshinCard> Cards = AshinCardCatalog::Build(List, Texts);
	if (!TestEqual(TEXT("entries"), Cards.Num(), 3))
	{
		return false;
	}
	TestEqual(TEXT("map"), Cards[0].GetMapAct(), FString(TEXT("act1")));
	TestTrue(TEXT("a card is not a map"), Cards[1].GetMapAct().IsEmpty());
	TestEqual(TEXT("comma in quotes"), Cards[1].Short, FString(TEXT("One, two.")));
	TestTrue(TEXT("question"), Cards[1].HasQuestion());
	TestEqual(TEXT("right answer"), Cards[1].Answers[Cards[1].RightAnswer], FString(TEXT("Y")));
	TestTrue(TEXT("no text"), Cards[2].Short.IsEmpty() && !Cards[2].HasQuestion());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinUiCardListTest, "Ashin.UI.EveryCardHasTagAndTitle", AshinUiTest::Flags)

bool FAshinUiCardListTest::RunTest(const FString& Parameters)
{
	const TArray<FAshinCard> Cards = AshinCardCatalog::Load();
	TestTrue(TEXT("the list is read"), Cards.Num() > 0);
	for (const FAshinCard& Card : Cards)
	{
		TestTrue(Card.Fact + TEXT(" is a tag"), FGameplayTag::RequestGameplayTag(FName(*Card.Fact), /*ErrorIfNotFound=*/false).IsValid());
		TestTrue(Card.Fact + TEXT(" has a title"), AshinUiText::Has(TEXT("card.") + Card.Fact));
		TestTrue(Card.Fact + TEXT(" has a section"), AshinUiText::Has(TEXT("journal.section.") + Card.Section));
		TestTrue(Card.Fact + TEXT(" has a category"), Card.Category.IsEmpty() || AshinUiText::Has(TEXT("category.") + Card.Category));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinUiVolumeTest, "Ashin.UI.VoiceVolumeButtonGoesRound", AshinUiTest::Flags)

bool FAshinUiVolumeTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("one step down"), UAshinMenuSubsystem::NextVolume(1.0f), 0.75f);
	TestEqual(TEXT("down to silence"), UAshinMenuSubsystem::NextVolume(0.25f), 0.0f);
	TestEqual(TEXT("from silence to full"), UAshinMenuSubsystem::NextVolume(0.0f), 1.0f);
	TestEqual(TEXT("a value between the steps"), UAshinMenuSubsystem::NextVolume(0.6f), 0.5f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinUiIntroTest, "Ashin.UI.Act1HasTwoIntroCards", AshinUiTest::Flags)

bool FAshinUiIntroTest::RunTest(const FString& Parameters)
{
	// Spec, check PR-10: two introduction cards, Ashin first.
	const TArray<FAshinCard> Intro = AshinCardCatalog::Load().FilterByPredicate([](const FAshinCard& Card) { return Card.Intro == TEXT("act1"); });
	if (TestEqual(TEXT("cards"), Intro.Num(), 2))
	{
		TestEqual(TEXT("first"), Intro[0].Fact, FString(TEXT("act1.card.ashin")));
		TestFalse(TEXT("both are read aloud"), Intro[0].Voice.IsEmpty() || Intro[1].Voice.IsEmpty());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinUiActionNamesTest, "Ashin.UI.EveryActionHasName", AshinUiTest::Flags)

bool FAshinUiActionNamesTest::RunTest(const FString& Parameters)
{
	const FAshinKeyBindings Bindings;
	for (const FAshinKeyBinding& Binding : Bindings.GetAll())
	{
		TestTrue(Binding.Id.ToString(), AshinUiText::Has(TEXT("action.") + Binding.Id.ToString()));
	}
	return true;
}

#endif
