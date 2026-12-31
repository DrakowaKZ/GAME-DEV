#include "Audio/AshinVoiceSubsystem.h"
#include "Engine/GameInstance.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace AshinVoiceSubsystemTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

	/** A table with two unrecorded lines, "first" and "second". */
	UDataTable* MakeTable()
	{
		UDataTable* Table = NewObject<UDataTable>();
		Table->RowStruct = FAshinVoiceLine::StaticStruct();
		FAshinVoiceLine Line;
		Line.Text = FText::FromString(TEXT("Text"));
		Table->AddRow(TEXT("first"), Line);
		Table->AddRow(TEXT("second"), Line);
		return Table;
	}

	FDataTableRowHandle Handle(const UDataTable* Table, FName Row)
	{
		FDataTableRowHandle Result;
		Result.DataTable = Table;
		Result.RowName = Row;
		return Result;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinVoiceReadingTest, "Ashin.Audio.UnrecordedLineLastsLongEnoughToRead", AshinVoiceSubsystemTest::Flags)

bool FAshinVoiceReadingTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("a short line has a minimum time"), UAshinVoiceSubsystem::ReadingSeconds(1), 2.f);
	TestEqual(TEXT("a long line grows with its length"), UAshinVoiceSubsystem::ReadingSeconds(150), 10.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinVoicePlayTest, "Ashin.Audio.VoiceLineStartsIsReplacedAndSkipped", AshinVoiceSubsystemTest::Flags)

bool FAshinVoicePlayTest::RunTest(const FString& Parameters)
{
	using namespace AshinVoiceSubsystemTest;

	UGameInstance* Game = NewObject<UGameInstance>(GetTransientPackage());
	UAshinVoiceSubsystem* Voice = NewObject<UAshinVoiceSubsystem>(Game);
	const UDataTable* Table = MakeTable();

	TestTrue(TEXT("known line starts"), Voice->PlayLine(Handle(Table, TEXT("first"))));
	TestEqual(TEXT("first line runs"), Voice->GetCurrentLine(), FName(TEXT("first")));

	TestTrue(TEXT("second line starts"), Voice->PlayLine(Handle(Table, TEXT("second"))));
	TestEqual(TEXT("second line replaced the first"), Voice->GetCurrentLine(), FName(TEXT("second")));

	AddExpectedError(TEXT("No voice line 'missing'"));
	TestFalse(TEXT("unknown line is refused"), Voice->PlayLine(Handle(Table, TEXT("missing"))));
	TestEqual(TEXT("and does not cut the running one"), Voice->GetCurrentLine(), FName(TEXT("second")));

	Voice->SkipLine();
	TestTrue(TEXT("skip ends the line"), Voice->GetCurrentLine().IsNone());

	Voice->PlayLine(Handle(Table, TEXT("first")));
	Voice->AdvanceLine(100.f, /*bGamePaused=*/true);
	TestEqual(TEXT("a line started in play waits during a pause"), Voice->GetCurrentLine(), FName(TEXT("first")));
	Voice->AdvanceLine(1.f, /*bGamePaused=*/false);
	TestEqual(TEXT("and goes on afterwards"), Voice->GetCurrentLine(), FName(TEXT("first")));
	Voice->AdvanceLine(1.f, /*bGamePaused=*/false);
	TestTrue(TEXT("and ends when its time is up"), Voice->GetCurrentLine().IsNone());
	return true;
}

#endif
