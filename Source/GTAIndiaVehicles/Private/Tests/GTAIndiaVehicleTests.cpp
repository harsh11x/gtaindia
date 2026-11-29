// Copyright (c) Chowk Interactive. All rights reserved.

#include "Misc/AutomationTest.h"

#include "GTAIndiaVehicleDataAsset.h"
#include "GTAIndiaVehicleEntryInterface.h"
#include "GTAIndiaWheeledMovementComponent.h"
#include "GTAIndiaWheeledVehicle.h"

#if WITH_DEV_AUTOMATION_TESTS

// GTAIndia.Vehicles.DataAssetValidation
// A data asset with a typo must be rejected, and the shipped hatchback defaults must pass.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FGTAIndiaVehicleDataAssetTest,
	"GTAIndia.Vehicles.DataAssetValidation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FGTAIndiaVehicleDataAssetTest::RunTest(const FString& Parameters)
{
	UVehicleDataAsset* Data = NewObject<UVehicleDataAsset>();
	if (!TestNotNull(TEXT("Hatchback data asset instantiates"), Data))
	{
		return false;
	}

	FText Error;
	TestTrue(TEXT("Default hatchback data validates"), Data->Validate(Error));
	TestTrue(TEXT("No error text on a valid asset"), Error.IsEmpty());

	TestTrue(TEXT("Torque curve peaks above idle"), Data->SampleTorqueNm(4200.f) > Data->SampleTorqueNm(800.f));
	TestTrue(TEXT("Torque curve clamps below the first point"), FMath::IsNearlyEqual(Data->SampleTorqueNm(0.f), Data->TorqueCurve[0].Y));
	TestTrue(TEXT("Torque curve clamps above the last point"), FMath::IsNearlyEqual(Data->SampleTorqueNm(9000.f), Data->TorqueCurve.Last().Y));

	Data->MassKg = 0.f;
	TestFalse(TEXT("Zero mass is rejected"), Data->Validate(Error));
	TestFalse(TEXT("The failure explains itself"), Error.IsEmpty());
	Data->MassKg = 1180.f;

	Data->GearRatios = {2.0f, 3.0f};
	TestFalse(TEXT("Gear ratios that do not descend are rejected"), Data->Validate(Error));
	Data->GearRatios = {3.6f, 2.1f, 1.4f, 1.0f, 0.8f};

	Data->UpShiftRpm = 1500.f;
	Data->DownShiftRpm = 1900.f;
	TestFalse(TEXT("An upshift point below the downshift point is rejected"), Data->Validate(Error));
	Data->UpShiftRpm = 5500.f;
	Data->DownShiftRpm = 1900.f;

	TestTrue(TEXT("Restored data validates again"), Data->Validate(Error));

	return true;
}

// GTAIndia.Vehicles.Gearbox
// The automatic gearbox maths is pure, so it is unit tested without a world or a physics tick.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FGTAIndiaVehicleGearboxTest,
	"GTAIndia.Vehicles.Gearbox",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FGTAIndiaVehicleGearboxTest::RunTest(const FString& Parameters)
{
	UVehicleDataAsset* Data = NewObject<UVehicleDataAsset>();
	if (!TestNotNull(TEXT("Data asset instantiates"), Data))
	{
		return false;
	}

	TestTrue(TEXT("A stationary car idles, not stalls"),
		FMath::IsNearlyEqual(UGTAIndiaWheeledMovementComponent::ComputeEngineRpm(0.f, Data->GearRatios[0], Data->FinalDriveRatio, Data->WheelRadiusCm, Data->IdleRpm), Data->IdleRpm));

	const float RpmInFirst = UGTAIndiaWheeledMovementComponent::ComputeEngineRpm(1500.f, Data->GearRatios[0], Data->FinalDriveRatio, Data->WheelRadiusCm, Data->IdleRpm);
	const float RpmInTop = UGTAIndiaWheeledMovementComponent::ComputeEngineRpm(1500.f, Data->GearRatios.Last(), Data->FinalDriveRatio, Data->WheelRadiusCm, Data->IdleRpm);
	TestTrue(TEXT("A lower gear turns the engine faster"), RpmInFirst > RpmInTop);

	const int32 CrawlingGear = UGTAIndiaWheeledMovementComponent::SelectGearForSpeed(200.f, *Data, 0);
	const int32 MotorwayGear = UGTAIndiaWheeledMovementComponent::SelectGearForSpeed(4000.f, *Data, 0);
	TestEqual(TEXT("Crawling stays in first"), CrawlingGear, 0);
	TestTrue(TEXT("Motorway speed is above first gear"), MotorwayGear > 0);
	TestTrue(TEXT("Motorway speed stays inside the gearbox"), MotorwayGear < Data->GearRatios.Num());

	// Shifting is reversible: coming back down through the speeds must not stick in a high gear.
	const int32 BackToTown = UGTAIndiaWheeledMovementComponent::SelectGearForSpeed(600.f, *Data, MotorwayGear);
	TestTrue(TEXT("Slowing down selects a lower gear again"), BackToTown < MotorwayGear);

	return true;
}

// GTAIndia.Vehicles.EntryContract
// The vehicle must actually expose the entry interface the character and HUD trace for.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FGTAIndiaVehicleEntryContractTest,
	"GTAIndia.Vehicles.EntryContract",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FGTAIndiaVehicleEntryContractTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("The hatchback implements the vehicle entry interface"),
		AGTAIndiaWheeledVehicle::StaticClass()->ImplementsInterface(UGTAIndiaVehicleEntryInterface::StaticClass()));

	const AGTAIndiaWheeledVehicle* Vehicle = GetDefault<AGTAIndiaWheeledVehicle>();
	if (!TestNotNull(TEXT("Hatchback class defaults load"), Vehicle))
	{
		return false;
	}

	TestFalse(TEXT("A vehicle with no driver and no candidate cannot be entered"), Vehicle->CanBeEnteredBy(nullptr));

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
