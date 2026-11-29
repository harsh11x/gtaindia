// Copyright (c) Chowk Interactive. All rights reserved.

#include "Misc/AutomationTest.h"

#include "GTAIndiaFrontEndSettings.h"
#include "GTAIndiaGameUserSettings.h"
#include "GTAIndiaSaveGame.h"
#include "GTAIndiaSaveSubsystem.h"

#if WITH_DEV_AUTOMATION_TESTS

// GTAIndia.FrontEnd.MenuMaps
// The menu holds no gameplay; this is the only thing that decides which maps get it.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FGTAIndiaFrontEndMenuMapTest,
	"GTAIndia.FrontEnd.MenuMaps",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FGTAIndiaFrontEndMenuMapTest::RunTest(const FString& Parameters)
{
	const TArray<FString> MenuMaps = {TEXT("MainMenu")};

	TestTrue(TEXT("Short map name is a menu map"), UGTAIndiaFrontEndSettings::ShouldUseFrontEnd(TEXT("MainMenu"), MenuMaps));
	TestTrue(TEXT("Long package path is a menu map"), UGTAIndiaFrontEndSettings::ShouldUseFrontEnd(TEXT("/Game/Maps/MainMenu.MainMenu"), MenuMaps));
	TestTrue(TEXT("Matching is case-insensitive"), UGTAIndiaFrontEndSettings::ShouldUseFrontEnd(TEXT("mainmenu"), MenuMaps));
	TestFalse(TEXT("The greybox is gameplay"), UGTAIndiaFrontEndSettings::ShouldUseFrontEnd(TEXT("/Game/Maps/ProvingBlock"), MenuMaps));
	TestFalse(TEXT("An empty map name is not the front end"), UGTAIndiaFrontEndSettings::ShouldUseFrontEnd(FString(), MenuMaps));
	TestFalse(TEXT("No configured menu maps means no front end"), UGTAIndiaFrontEndSettings::ShouldUseFrontEnd(TEXT("MainMenu"), TArray<FString>()));

	const UGTAIndiaFrontEndSettings* Settings = GetDefault<UGTAIndiaFrontEndSettings>();
	if (TestNotNull(TEXT("Front-end settings load"), Settings))
	{
		TestTrue(TEXT("Config lists MainMenu"), Settings->MenuMaps.Contains(TEXT("MainMenu")));
		TestFalse(TEXT("New Game points at a map"), Settings->FirstMissionMap.IsEmpty());
	}

	return true;
}

// GTAIndia.FrontEnd.UserSettings
// The Settings page writes through these, and a bad ini value must not reach the camera.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FGTAIndiaFrontEndUserSettingsTest,
	"GTAIndia.FrontEnd.UserSettings",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FGTAIndiaFrontEndUserSettingsTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Sensitivity floor"), UGTAIndiaGameUserSettings::ClampSensitivity(-4.f), 0.2f);
	TestEqual(TEXT("Sensitivity ceiling"), UGTAIndiaGameUserSettings::ClampSensitivity(50.f), 3.f);
	TestEqual(TEXT("A sane sensitivity is untouched"), UGTAIndiaGameUserSettings::ClampSensitivity(1.4f), 1.4f);

	UGTAIndiaGameUserSettings* Settings = NewObject<UGTAIndiaGameUserSettings>();
	if (!TestNotNull(TEXT("User settings instantiate"), Settings))
	{
		return false;
	}

	Settings->SetMouseSensitivity(10.f);
	TestEqual(TEXT("The setter clamps before storing"), Settings->MouseSensitivity, 3.f);

	Settings->SetInvertLookY(true);
	TestTrue(TEXT("Invert Y sticks"), Settings->bInvertLookY);
	Settings->SetShowCrosshair(false);
	TestFalse(TEXT("Crosshair toggle sticks"), Settings->bShowCrosshair);

	return true;
}

// GTAIndia.FrontEnd.SaveSlots
// Load Game lists three fixed slots; the names must be stable across releases.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FGTAIndiaFrontEndSaveSlotTest,
	"GTAIndia.FrontEnd.SaveSlots",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FGTAIndiaFrontEndSaveSlotTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Three slots exist"), UGTAIndiaSaveSubsystem::SlotCount, 3);
	TestEqual(TEXT("Slot 1 disk name"), UGTAIndiaSaveSubsystem::MakeSlotName(0), FString(TEXT("GTAIndia_Slot1")));
	TestEqual(TEXT("Slot 3 disk name"), UGTAIndiaSaveSubsystem::MakeSlotName(2), FString(TEXT("GTAIndia_Slot3")));
	TestEqual(TEXT("Negative index clamps to slot 1"), UGTAIndiaSaveSubsystem::MakeSlotName(-7), FString(TEXT("GTAIndia_Slot1")));
	TestEqual(TEXT("Too-large index clamps to the last slot"), UGTAIndiaSaveSubsystem::MakeSlotName(99), FString(TEXT("GTAIndia_Slot3")));

	TestEqual(TEXT("Easy is labelled"), UGTAIndiaSaveSubsystem::DescribeDifficulty(EGTAIndiaDifficulty::Easy).ToString(), FString(TEXT("Easy")));
	TestEqual(TEXT("Normal is labelled"), UGTAIndiaSaveSubsystem::DescribeDifficulty(EGTAIndiaDifficulty::Normal).ToString(), FString(TEXT("Normal")));
	TestEqual(TEXT("Hard is labelled"), UGTAIndiaSaveSubsystem::DescribeDifficulty(EGTAIndiaDifficulty::Hard).ToString(), FString(TEXT("Hard")));

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
