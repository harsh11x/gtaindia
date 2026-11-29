// Copyright (c) Chowk Interactive. All rights reserved.

#include "Misc/AutomationTest.h"

#include "GTAIndiaCityGenerator.h"

#if WITH_DEV_AUTOMATION_TESTS

// GTAIndia.City.Layout
// The district table decides what exists where; a bad rectangle would build city in the sea.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FGTAIndiaCityLayoutTest,
	"GTAIndia.City.Layout",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FGTAIndiaCityLayoutTest::RunTest(const FString& Parameters)
{
	const AGTAIndiaCityGenerator* City = GetDefault<AGTAIndiaCityGenerator>();
	if (!TestNotNull(TEXT("City generator defaults load"), City))
	{
		return false;
	}

	TestEqual(TEXT("The city is 10 km across"), AGTAIndiaCityGenerator::CitySizeM, 10000.f);
	TestTrue(TEXT("At least ten districts"), City->Districts.Num() >= 10);

	FString Error;
	TestTrue(TEXT("The shipped layout is valid"), AGTAIndiaCityGenerator::DistrictsAreValid(City->Districts, Error));
	TestTrue(TEXT("No error text for a valid layout"), Error.IsEmpty());

	const FGTAIndiaDistrictDef* Bazaar = AGTAIndiaCityGenerator::FindDistrictAt(City->Districts, FVector2D(-1300.f, -400.f));
	if (TestNotNull(TEXT("The bazaar point is on land"), Bazaar))
	{
		TestEqual(TEXT("That point is Chowk Bazaar"), Bazaar->Name, FString(TEXT("Chowk Bazaar")));
		TestEqual(TEXT("The bazaar is a market district"), static_cast<int32>(Bazaar->Type), static_cast<int32>(EGTAIndiaDistrictType::Market));
	}

	TestNull(TEXT("The south-west sea is water"), AGTAIndiaCityGenerator::FindDistrictAt(City->Districts, FVector2D(4800.f, 4800.f)));
	TestNull(TEXT("The creek between island and east bank is water"), AGTAIndiaCityGenerator::FindDistrictAt(City->Districts, FVector2D(0.f, 1600.f)));

	// A deliberately broken layout must be rejected rather than built.
	TArray<FGTAIndiaDistrictDef> Broken = City->Districts;
	Broken[0].MaxM = Broken[0].MinM - FVector2D(10.f, 10.f);
	TestFalse(TEXT("An inverted district rectangle is rejected"), AGTAIndiaCityGenerator::DistrictsAreValid(Broken, Error));
	TestFalse(TEXT("The failure names itself"), Error.IsEmpty());

	Broken = City->Districts;
	Broken[1].MaxHeightM = Broken[1].MinHeightM;
	TestFalse(TEXT("An empty height range is rejected"), AGTAIndiaCityGenerator::DistrictsAreValid(Broken, Error));

	Broken = City->Districts;
	Broken[2].MaxM.X = 9000.f;
	TestFalse(TEXT("A district outside the city is rejected"), AGTAIndiaCityGenerator::DistrictsAreValid(Broken, Error));

	return true;
}

// GTAIndia.City.PedestrianAnchors
// NPCs stand on footpaths, never in the sea or on an arterial: the anchors decide that, so they are
// checked without a world or a navmesh.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FGTAIndiaCityPedestrianAnchorsTest,
	"GTAIndia.City.PedestrianAnchors",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FGTAIndiaCityPedestrianAnchorsTest::RunTest(const FString& Parameters)
{
	const AGTAIndiaCityGenerator* City = GetDefault<AGTAIndiaCityGenerator>();
	if (!TestNotNull(TEXT("City generator defaults load"), City))
	{
		return false;
	}

	const TArray<FGTAIndiaPedAnchor> Anchors = AGTAIndiaCityGenerator::BuildPedestrianAnchors(City->Districts, City->ArterialWidthM, City->Seed, 4000);
	TestTrue(TEXT("The city has footpath anchors"), Anchors.Num() > 500);

	bool bAllInsideCity = true;
	bool bAllOnFootpathHeight = true;
	bool bAnyInMarket = false;
	for (const FGTAIndiaPedAnchor& Anchor : Anchors)
	{
		if (FMath::Abs(Anchor.PositionM.X) > AGTAIndiaCityGenerator::CitySizeM * 0.5f || FMath::Abs(Anchor.PositionM.Y) > AGTAIndiaCityGenerator::CitySizeM * 0.5f)
		{
			bAllInsideCity = false;
		}
		if (!FMath::IsNearlyEqual(Anchor.GroundZM, 0.30f, 0.01f))
		{
			bAllOnFootpathHeight = false;
		}
		if (Anchor.DistrictType == EGTAIndiaDistrictType::Market)
		{
			bAnyInMarket = true;
		}
	}

	TestTrue(TEXT("Every anchor is inside the city" ), bAllInsideCity);
	TestTrue(TEXT("Every anchor stands on the footpath surface"), bAllOnFootpathHeight);
	TestTrue(TEXT("The bazaar has anchors for vendors"), bAnyInMarket);

	const TArray<FGTAIndiaPedAnchor> Repeat = AGTAIndiaCityGenerator::BuildPedestrianAnchors(City->Districts, City->ArterialWidthM, City->Seed, 4000);
	TestEqual(TEXT("Anchors are deterministic for a seed"), Repeat.Num(), Anchors.Num());

	return true;
}

// GTAIndia.City.Plan
// The plan is plain data built without a world, so the whole city can be planned off the game thread
// and must be deterministic: same districts + seed, same instances.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FGTAIndiaCityPlanTest,
	"GTAIndia.City.Plan",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FGTAIndiaCityPlanTest::RunTest(const FString& Parameters)
{
	const AGTAIndiaCityGenerator* City = GetDefault<AGTAIndiaCityGenerator>();
	if (!TestNotNull(TEXT("City generator defaults load"), City))
	{
		return false;
	}

	int32 InstanceCount = 0;
	int32 BuildingCount = 0;
	TestTrue(TEXT("The plan builds"), AGTAIndiaCityGenerator::BuildPlanForTest(City->Districts, City->Seed, InstanceCount, BuildingCount));
	TestTrue(TEXT("The plan holds the whole city"), InstanceCount > 50000);
	TestTrue(TEXT("Buildings are planned"), BuildingCount > 10000);

	int32 RepeatInstances = 0;
	int32 RepeatBuildings = 0;
	AGTAIndiaCityGenerator::BuildPlanForTest(City->Districts, City->Seed, RepeatInstances, RepeatBuildings);
	TestEqual(TEXT("Planning the same seed twice gives the same instance count"), RepeatInstances, InstanceCount);
	TestEqual(TEXT("Planning the same seed twice gives the same building count"), RepeatBuildings, BuildingCount);

	int32 OtherSeedInstances = 0;
	int32 OtherSeedBuildings = 0;
	AGTAIndiaCityGenerator::BuildPlanForTest(City->Districts, City->Seed + 1, OtherSeedInstances, OtherSeedBuildings);
	TestTrue(TEXT("A different seed gives a different city"), OtherSeedInstances != InstanceCount);

	// Walking off the sea face must land on water, not fall out of the world.
	TestEqual(TEXT("The sea surface has collision"),
		AGTAIndiaCityGenerator::CountCollidableInstancesForTest(City->Districts, City->Seed, EGTAIndiaInstanceCategory::Water), 1);

	// Every district slab is solid ground too.
	TestEqual(TEXT("Every district land slab has collision"),
		AGTAIndiaCityGenerator::CountCollidableInstancesForTest(City->Districts, City->Seed, EGTAIndiaInstanceCategory::Land), City->Districts.Num());

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
