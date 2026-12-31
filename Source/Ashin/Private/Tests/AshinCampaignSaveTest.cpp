#include "Core/Save/AshinCampaignSave.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace AshinCampaignSaveTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

	FGameplayTag Tag(const TCHAR* Name)
	{
		return FGameplayTag::RequestGameplayTag(FName(Name), /*ErrorIfNotFound=*/false);
	}

	/** A main route that has finished act I without finding the optional sketch. */
	FAshinCampaignRecord FinishedAct1()
	{
		FAshinCampaignRecord Record;
		Record.Campaign.EnterScene(Tag(TEXT("act1.scene08")));
		Record.Campaign.SetCheckpoint(Tag(TEXT("act1.cp7")));
		Record.Campaign.AddFact(Tag(TEXT("act1.item.staff")));
		Record.Campaign.AddFact(Tag(TEXT("act1.card.bumyn")));
		Record.Campaign.AddFact(Tag(TEXT("act1.completed")));
		return Record;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinReplayKeepsRouteTest, "Ashin.Save.ReplaySharesOnlyCards", AshinCampaignSaveTest::Flags)

bool FAshinReplayKeepsRouteTest::RunTest(const FString& Parameters)
{
	using namespace AshinCampaignSaveTest;
	FAshinCampaignRecord Record = FinishedAct1();
	TestTrue(TEXT("finished act can be replayed"), Record.CanReplay(TEXT("act1")));
	TestFalse(TEXT("unfinished act cannot"), Record.CanReplay(TEXT("act2")));

	Record.BeginReplay(TEXT("act1"));
	TestEqual(TEXT("act I starts with nothing"), Record.Replay.Facts.Num(), 0);
	TestFalse(TEXT("no checkpoint yet"), Record.Replay.Checkpoint.IsValid());

	FAshinChapterProgress Session = Record.Replay;
	Session.SetCheckpoint(Tag(TEXT("act1.cp2")));
	Session.AddFact(Tag(TEXT("act1.item.sling")));
	Session.AddFact(Tag(TEXT("act1.card.sign_sketch")));
	Session.AddFact(Tag(TEXT("act1.card.bumyn")));
	Record.CaptureReplay(Session);
	Record.CaptureReplay(Session);

	TestTrue(TEXT("replay has its own place"), Record.Replay.Checkpoint == Tag(TEXT("act1.cp2")));
	TestTrue(TEXT("main route kept its place"), Record.Campaign.Checkpoint == Tag(TEXT("act1.cp7")));
	TestFalse(TEXT("items stay in the replay"), Record.Campaign.HasFact(Tag(TEXT("act1.item.sling"))));
	TestTrue(TEXT("new card is shared"), Record.Campaign.HasFact(Tag(TEXT("act1.card.sign_sketch"))));
	TestEqual(TEXT("one new fact, no duplicates"), Record.Campaign.Facts.Num(), 4);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinReplayEarlierActsTest, "Ashin.Save.ReplayKeepsEarlierActs", AshinCampaignSaveTest::Flags)

bool FAshinReplayEarlierActsTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("staff comes to act II"), FAshinCampaignRecord::IsFromEarlierAct(TEXT("act1.item.staff"), TEXT("act2")));
	TestFalse(TEXT("act II itself starts over"), FAshinCampaignRecord::IsFromEarlierAct(TEXT("act2.map"), TEXT("act2")));
	TestFalse(TEXT("later acts are not known yet"), FAshinCampaignRecord::IsFromEarlierAct(TEXT("act3.map"), TEXT("act2")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinCampaignBytesTest, "Ashin.Save.RecordSurvivesBytes", AshinCampaignSaveTest::Flags)

bool FAshinCampaignBytesTest::RunTest(const FString& Parameters)
{
	using namespace AshinCampaignSaveTest;
	UAshinCampaignSave* Save = NewObject<UAshinCampaignSave>();
	Save->Format = UAshinCampaignSave::CurrentFormat;
	Save->Record = FinishedAct1();
	Save->Record.Campaign.SetSafeLocation(FVector(120.0, 0.0, 50.0));

	TArray<uint8> Bytes;
	TestTrue(TEXT("written"), UGameplayStatics::SaveGameToMemory(Save, Bytes));
	const UAshinCampaignSave* Loaded = Cast<UAshinCampaignSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
	if (!TestNotNull(TEXT("read"), Loaded))
	{
		return false;
	}
	const FAshinChapterProgress& Campaign = Loaded->Record.Campaign;
	TestEqual(TEXT("format"), Loaded->Format, Save->Format);
	TestTrue(TEXT("facts"), Campaign.Facts == Save->Record.Campaign.Facts);
	TestTrue(TEXT("scene"), Campaign.Scene == Tag(TEXT("act1.scene08")));
	TestTrue(TEXT("checkpoint"), Campaign.Checkpoint == Tag(TEXT("act1.cp7")));
	TestTrue(TEXT("safe place"), Campaign.bHasSafeLocation && Campaign.SafeLocation.Equals(FVector(120.0, 0.0, 50.0)));
	return true;
}

#endif
