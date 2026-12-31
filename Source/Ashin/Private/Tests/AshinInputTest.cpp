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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinKeySwapTest, "Ashin.Input.TakenKeySwapsActions",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FAshinKeySwapTest::RunTest(const FString& Parameters)
{
	FAshinKeyBindings Bindings;
	Bindings.Assign(TEXT("Jump"), EKeys::LeftShift);
	TestTrue(TEXT("jump has the new key"), Bindings.Find(TEXT("Jump"), false) == EKeys::LeftShift);
	TestTrue(TEXT("roll has the former key of the jump"), Bindings.Find(TEXT("Roll"), false) == EKeys::SpaceBar);
	TestTrue(TEXT("the gamepad is untouched"), Bindings.Find(TEXT("Jump"), true) == EKeys::Gamepad_FaceButton_Bottom);

	Bindings.Assign(TEXT("Staff"), EKeys::Left);
	TestTrue(TEXT("arrows are refused"), Bindings.Find(TEXT("Staff"), false) == EKeys::F);
	Bindings.Assign(TEXT("MoveLeft"), EKeys::Gamepad_FaceButton_Top);
	TestEqual(TEXT("movement takes no gamepad key"), Bindings.FindOwner(EKeys::Gamepad_FaceButton_Top), FName(TEXT("LookAhead")));

	UAshinInputActions* Actions = NewObject<UAshinInputActions>();
	Actions->Build();
	Actions->MapKeys(Bindings);
	for (const FEnhancedActionKeyMapping& Mapping : Actions->Gameplay->GetMappings())
	{
		if (Mapping.Key == EKeys::LeftShift)
		{
			TestTrue(TEXT("the game uses the new key"), Mapping.Action == Actions->Jump);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshinKeySaveTest, "Ashin.Input.ChosenKeysAreKept",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FAshinKeySaveTest::RunTest(const FString& Parameters)
{
	FAshinKeyBindings Bindings;
	TestEqual(TEXT("nothing to save at first"), Bindings.Save().Num(), 0);
	Bindings.Assign(TEXT("Jump"), EKeys::LeftShift);
	Bindings.Assign(TEXT("Staff"), EKeys::Gamepad_LeftShoulder);

	FAshinKeyBindings Loaded;
	Loaded.Load(Bindings.Save());
	TestTrue(TEXT("same after loading"), Loaded.Save() == Bindings.Save());

	Loaded.Load({ TEXT("Jump Keyboard F"), TEXT("Staff Gamepad Gamepad_LeftShoulder") });
	TestTrue(TEXT("a repeated key resets the keyboard"), Loaded.Find(TEXT("Jump"), false) == EKeys::SpaceBar);
	TestTrue(TEXT("and leaves the gamepad"), Loaded.Find(TEXT("Staff"), true) == EKeys::Gamepad_LeftShoulder);

	Loaded.Reset(/*bGamepad=*/true);
	TestEqual(TEXT("reset"), Loaded.Save().Num(), 0);
	return true;
}

#endif
