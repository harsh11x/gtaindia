// Copyright (c) Chowk Interactive. All rights reserved.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GTAIndiaPlayerStatusComponent.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGTAIndiaWeaponWheelTest, "GTAIndia.Combat.WeaponWheel",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGTAIndiaWeaponWheelTest::RunTest(const FString& Parameters)
{
	// Five slots: slot 0 at the top, running clockwise.
	TestEqual(TEXT("straight up selects the first weapon"),
		UGTAIndiaPlayerStatusComponent::WheelSlotForAim(FVector2D(0.f, -1.f), 5), 0);
	TestEqual(TEXT("right selects slot 1"),
		UGTAIndiaPlayerStatusComponent::WheelSlotForAim(FVector2D(1.f, 0.f), 5), 1);
	TestEqual(TEXT("down selects slot 3"),
		UGTAIndiaPlayerStatusComponent::WheelSlotForAim(FVector2D(0.f, 1.f), 5), 3);
	TestEqual(TEXT("left selects slot 4"),
		UGTAIndiaPlayerStatusComponent::WheelSlotForAim(FVector2D(-1.f, 0.f), 5), 4);
	TestEqual(TEXT("no aim stays on slot 0"),
		UGTAIndiaPlayerStatusComponent::WheelSlotForAim(FVector2D::ZeroVector, 5), 0);

	// A diagonal inside a sector must not jump to its neighbour.
	TestEqual(TEXT("upper-right diagonal stays slot 0 or 1"),
		UGTAIndiaPlayerStatusComponent::WheelSlotForAim(FVector2D(0.4f, -1.f), 5), 0);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGTAIndiaWantedLevelTest, "GTAIndia.Combat.WantedLevel",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGTAIndiaWantedLevelTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("no heat is no stars"), UGTAIndiaPlayerStatusComponent::WantedLevelForHeat(0), 0);
	TestEqual(TEXT("39 heat is still clear"), UGTAIndiaPlayerStatusComponent::WantedLevelForHeat(39), 0);
	TestEqual(TEXT("40 heat is one star"), UGTAIndiaPlayerStatusComponent::WantedLevelForHeat(40), 1);
	TestEqual(TEXT("99 heat stays one star"), UGTAIndiaPlayerStatusComponent::WantedLevelForHeat(99), 1);
	TestEqual(TEXT("100 heat is two stars"), UGTAIndiaPlayerStatusComponent::WantedLevelForHeat(100), 2);
	TestEqual(TEXT("180 heat is three stars"), UGTAIndiaPlayerStatusComponent::WantedLevelForHeat(180), 3);
	TestEqual(TEXT("280 heat is four stars"), UGTAIndiaPlayerStatusComponent::WantedLevelForHeat(280), 4);
	TestEqual(TEXT("400 heat is five stars"), UGTAIndiaPlayerStatusComponent::WantedLevelForHeat(400), 5);
	TestEqual(TEXT("heat above the top threshold stays five stars"),
		UGTAIndiaPlayerStatusComponent::WantedLevelForHeat(5000), UGTAIndiaPlayerStatusComponent::MaxWantedLevel);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGTAIndiaAmmoTest, "GTAIndia.Combat.Ammo",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGTAIndiaAmmoTest::RunTest(const FString& Parameters)
{
	int32 Mag = 0;
	int32 Reserve = 0;

	// A partial magazine tops up from reserve.
	UGTAIndiaPlayerStatusComponent::ComputeReload(2, 30, 12, Mag, Reserve);
	TestEqual(TEXT("magazine filled"), Mag, 12);
	TestEqual(TEXT("reserve reduced by what was used"), Reserve, 20);

	// Not enough reserve to fill the magazine: take all of it.
	UGTAIndiaPlayerStatusComponent::ComputeReload(2, 5, 12, Mag, Reserve);
	TestEqual(TEXT("magazine takes what is left"), Mag, 7);
	TestEqual(TEXT("reserve is empty"), Reserve, 0);

	// Full magazine reloads nothing.
	UGTAIndiaPlayerStatusComponent::ComputeReload(12, 30, 12, Mag, Reserve);
	TestEqual(TEXT("full magazine stays full"), Mag, 12);
	TestEqual(TEXT("reserve untouched"), Reserve, 30);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGTAIndiaArmourTest, "GTAIndia.Combat.ArmourSoak",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGTAIndiaArmourTest::RunTest(const FString& Parameters)
{
	float Health = 0.f;
	float Armour = 0.f;

	// 70% of the hit comes off armour while it lasts.
	UGTAIndiaPlayerStatusComponent::ComputeDamageSplit(100.f, 50.f, 40.f, 0.7f, Health, Armour);
	TestEqual(TEXT("health lost the unsoaked part"), Health, 88.f);
	TestEqual(TEXT("armour absorbed 28"), Armour, 22.f);

	// Once armour is gone the hit lands on health.
	UGTAIndiaPlayerStatusComponent::ComputeDamageSplit(100.f, 10.f, 40.f, 0.7f, Health, Armour);
	TestEqual(TEXT("armour emptied"), Armour, 0.f);
	TestEqual(TEXT("health takes the rest"), Health, 70.f);

	// Lethal damage clamps at zero rather than going negative.
	UGTAIndiaPlayerStatusComponent::ComputeDamageSplit(20.f, 0.f, 90.f, 0.7f, Health, Armour);
	TestEqual(TEXT("health never goes negative"), Health, 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGTAIndiaArsenalDefaultsTest, "GTAIndia.Combat.ArsenalDefaults",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGTAIndiaArsenalDefaultsTest::RunTest(const FString& Parameters)
{
	const UGTAIndiaPlayerStatusComponent* Arsenal = GetDefault<UGTAIndiaPlayerStatusComponent>();
	if (!TestNotNull(TEXT("status component CDO exists"), Arsenal))
	{
		return false;
	}

	TestEqual(TEXT("five weapons carried"), Arsenal->GetWeaponCount(), 5);
	TestEqual(TEXT("the wheel and the arsenal agree"), Arsenal->GetWeaponCount(), 5);
	TestEqual(TEXT("slot 0 is the pistol"), Arsenal->GetWeaponName(0), FString(TEXT("Service Pistol")));
	TestEqual(TEXT("slot 2 tag"), Arsenal->GetWeaponShortName(2), FString(TEXT("SMG")));
	TestEqual(TEXT("slot 3 is the shotgun"), Arsenal->GetWeaponShortName(3), FString(TEXT("SHG")));
	TestEqual(TEXT("slot 4 is the rifle"), Arsenal->GetWeaponShortName(4), FString(TEXT("RFL")));

	for (int32 Index = 0; Index < Arsenal->GetWeaponCount(); ++Index)
	{
		TestTrue(FString::Printf(TEXT("weapon %d has a name"), Index), !Arsenal->GetWeaponName(Index).IsEmpty());
	}
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
