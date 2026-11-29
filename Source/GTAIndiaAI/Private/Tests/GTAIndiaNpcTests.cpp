// Copyright (c) Chowk Interactive. All rights reserved.

#include "Misc/AutomationTest.h"

#include "GTAIndiaNpcTypes.h"

#if WITH_DEV_AUTOMATION_TESTS

// GTAIndia.AI.NpcLooks
// Looks are sampled from a seed with no world, so the variety rules can be tested directly: children
// are smaller, adults are not, every role names itself and resamples identically.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FGTAIndiaNpcLooksTest,
	"GTAIndia.AI.NpcLooks",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FGTAIndiaNpcLooksTest::RunTest(const FString& Parameters)
{
	const FGTAIndiaNpcLook Child = SampleNpcLook(EGTAIndiaNpcRole::Child, 5);
	const FGTAIndiaNpcLook Man = SampleNpcLook(EGTAIndiaNpcRole::Man, 5);
	const FGTAIndiaNpcLook Woman = SampleNpcLook(EGTAIndiaNpcRole::Woman, 5);

	TestTrue(TEXT("A child is shorter than an adult"), Child.HeightScale < 0.8f);
	TestTrue(TEXT("An adult man is adult height"), Man.HeightScale > 0.9f);
	TestTrue(TEXT("A woman is adult height"), Woman.HeightScale > 0.85f);
	TestFalse(TEXT("Children have no moustache"), Child.bMoustache);
	TestTrue(TEXT("Women wear a saree"), Woman.bSaree);
	TestTrue(TEXT("Women have long hair"), Woman.bLongHair);

	TestFalse(TEXT("The child's skin material is set"), Child.SkinMaterial.IsNone());
	TestFalse(TEXT("The man's torso material is set"), Man.TorsoMaterial.IsNone());
	TestFalse(TEXT("The woman's accent material is set"), Woman.AccentMaterial.IsNone());

	// Every role must produce a usable look and a name.
	const EGTAIndiaNpcRole Roles[] = {
		EGTAIndiaNpcRole::Man, EGTAIndiaNpcRole::Woman, EGTAIndiaNpcRole::Child, EGTAIndiaNpcRole::Elder,
		EGTAIndiaNpcRole::Shopper, EGTAIndiaNpcRole::Dhobi, EGTAIndiaNpcRole::Milkman,
		EGTAIndiaNpcRole::NewspaperMan, EGTAIndiaNpcRole::ChaiVendor, EGTAIndiaNpcRole::VegetableVendor
	};

	for (const EGTAIndiaNpcRole Role : Roles)
	{
		const FGTAIndiaNpcLook Look = SampleNpcLook(Role, 42);
		TestFalse(TEXT("Every role has a skin material"), Look.SkinMaterial.IsNone());
		TestFalse(TEXT("Every role has a torso material"), Look.TorsoMaterial.IsNone());
		TestFalse(TEXT("Every role has a name"), NpcRoleName(Role).IsEmpty());
		TestTrue(TEXT("Every role is near human scale"), Look.HeightScale > 0.5f && Look.HeightScale < 1.1f);
	}

	TestEqual(TEXT("The dhobi carries a laundry-coloured prop"), SampleNpcLook(EGTAIndiaNpcRole::Dhobi, 9).PropMaterial, FName("M_PropCloth"));
	TestFalse(TEXT("Vendors that stand do not walk"), SampleNpcLook(EGTAIndiaNpcRole::ChaiVendor, 9).bWalking);

	const FGTAIndiaNpcLook Again = SampleNpcLook(EGTAIndiaNpcRole::Milkman, 77);
	const FGTAIndiaNpcLook Repeat = SampleNpcLook(EGTAIndiaNpcRole::Milkman, 77);
	TestEqual(TEXT("The same seed gives the same skin tone"), Repeat.SkinMaterial, Again.SkinMaterial);
	TestEqual(TEXT("The same seed gives the same height"), Repeat.HeightScale, Again.HeightScale);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
