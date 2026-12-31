#include "Core/Save/AshinCampaignSave.h"
#include "Core/Save/AshinSaveSubsystem.h"
#include "InputCoreTypes.h"
#include "Misc/AutomationTest.h"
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

#endif
