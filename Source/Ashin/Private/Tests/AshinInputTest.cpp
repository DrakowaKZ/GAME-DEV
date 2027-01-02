#include "InputAction.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "Misc/AutomationTest.h"
#include "Player/AshinInputSubsystem.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinInputDevicesTest, "Ashin.Input.EveryActionWorksOnBothDevices",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FAshinInputDevicesTest::RunTest(const FString& Parameters)
{
	UAshinInputActions* Actions = NewObject<UAshinInputActions>();
	Actions->Build();

	TSet<FKey> Keys;
	TMap<const UInputAction*, TSet<bool>> Devices;
	for (const FEnhancedActionKeyMapping& Mapping : Actions->Gameplay->GetMappings())
	{
		TestFalse(FString::Printf(TEXT("%s has one action"), *Mapping.Key.ToString()), Keys.Contains(Mapping.Key));
		Keys.Add(Mapping.Key);
		Devices.FindOrAdd(Mapping.Action).Add(Mapping.Key.IsGamepadKey());
	}

	TestEqual(TEXT("all ten actions are mapped"), Devices.Num(), 10);
	for (const TPair<const UInputAction*, TSet<bool>>& Pair : Devices)
	{
		TestEqual(FString::Printf(TEXT("%s has a keyboard and a gamepad key"), *Pair.Key->GetName()), Pair.Value.Num(), 2);
	}
	return true;
}

#endif
