// Copyright (c) Chowk Interactive. All rights reserved.

#include "Misc/AutomationTest.h"

#include "GTAIndiaCharacterBase.h"
#include "GTAIndiaMovementSettings.h"

#if WITH_DEV_AUTOMATION_TESTS

// GTAIndia.Character.VaultHeightProfile
// The vault decision is pure maths, so it is unit tested without a world.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FGTAIndiaVaultHeightProfileTest,
	"GTAIndia.Character.VaultHeightProfile",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FGTAIndiaVaultHeightProfileTest::RunTest(const FString& Parameters)
{
	const float MinHeight = 40.f;
	const float MaxHeight = 130.f;
	const float FeetZ = 100.f;

	TestTrue(TEXT("Kerb at 40 cm is vaultable"), AGTAIndiaCharacterBase::IsVaultableHeight(FeetZ + 40.f, FeetZ, MinHeight, MaxHeight));
	TestTrue(TEXT("Ledge at 110 cm is vaultable"), AGTAIndiaCharacterBase::IsVaultableHeight(FeetZ + 110.f, FeetZ, MinHeight, MaxHeight));
	TestTrue(TEXT("Chest-height 130 cm limit is vaultable"), AGTAIndiaCharacterBase::IsVaultableHeight(FeetZ + 130.f, FeetZ, MinHeight, MaxHeight));
	TestFalse(TEXT("Curb below 40 cm is walked over, not vaulted"), AGTAIndiaCharacterBase::IsVaultableHeight(FeetZ + 20.f, FeetZ, MinHeight, MaxHeight));
	TestFalse(TEXT("Top at 200 cm is a wall"), AGTAIndiaCharacterBase::IsVaultableHeight(FeetZ + 200.f, FeetZ, MinHeight, MaxHeight));
	TestFalse(TEXT("Surface below the feet is not vaultable"), AGTAIndiaCharacterBase::IsVaultableHeight(FeetZ - 50.f, FeetZ, MinHeight, MaxHeight));

	return true;
}

// GTAIndia.Character.MovementTuning
// Guards against a config typo making sprint slower than walking or a jump impossible.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FGTAIndiaMovementTuningTest,
	"GTAIndia.Character.MovementTuning",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FGTAIndiaMovementTuningTest::RunTest(const FString& Parameters)
{
	const UGTAIndiaMovementSettings* Settings = GetDefault<UGTAIndiaMovementSettings>();
	if (!TestNotNull(TEXT("Movement settings load"), Settings))
	{
		return false;
	}

	TestTrue(TEXT("Sprint is faster than walking"), Settings->SprintSpeed > Settings->WalkSpeed);
	TestTrue(TEXT("Walk speed is plausible for a human (100-600 cm/s)"), Settings->WalkSpeed >= 100.f && Settings->WalkSpeed <= 600.f);
	TestTrue(TEXT("Jump height is plausible (200-900 cm/s)"), Settings->JumpZVelocity >= 200.f && Settings->JumpZVelocity <= 900.f);
	TestTrue(TEXT("Vault range is ordered"), Settings->VaultMaxHeight > Settings->VaultMinHeight);
	TestTrue(TEXT("Camera boom is positive"), Settings->CameraBoomLength > 0.f);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
