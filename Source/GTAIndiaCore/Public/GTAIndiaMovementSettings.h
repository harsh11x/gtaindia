// Copyright (c) Chowk Interactive. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GTAIndiaMovementSettings.generated.h"

/**
 * Movement tuning for the on-foot player.
 *
 * Values live in Config/DefaultGame.ini under
 * [/Script/GTAIndiaCore.GTAIndiaMovementSettings] so designers can tune without recompiling
 * and no gameplay number is hard-coded in the character class.
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Movement Tuning"))
class GTAINDIACORE_API UGTAIndiaMovementSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UGTAIndiaMovementSettings();

	/** Normal walking speed, cm/s. */
	UPROPERTY(Config, EditAnywhere, Category = "Walking", meta = (ClampMin = "50.0", Units = "cm/s"))
	float WalkSpeed = 320.f;

	/** Sprint speed, cm/s. Stamina gating arrives in U4. */
	UPROPERTY(Config, EditAnywhere, Category = "Walking", meta = (ClampMin = "50.0", Units = "cm/s"))
	float SprintSpeed = 640.f;

	/** How quickly the character turns towards its movement direction, deg/s. */
	UPROPERTY(Config, EditAnywhere, Category = "Walking", meta = (ClampMin = "0.0"))
	float RotationRateYaw = 540.f;

	/** Initial upwards velocity of a jump, cm/s. */
	UPROPERTY(Config, EditAnywhere, Category = "Jump", meta = (ClampMin = "0.0"))
	float JumpZVelocity = 440.f;

	/** Air control while jumping, 0..1. */
	UPROPERTY(Config, EditAnywhere, Category = "Jump", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float AirControl = 0.35f;

	/** Deceleration when no input is held, cm/s^2. */
	UPROPERTY(Config, EditAnywhere, Category = "Walking", meta = (ClampMin = "0.0"))
	float BrakingDecelerationWalking = 2200.f;

	/** How far ahead the interact key looks for a vehicle, cm. */
	UPROPERTY(Config, EditAnywhere, Category = "Interaction", meta = (ClampMin = "10.0", Units = "cm"))
	float InteractReach = 280.f;

	/** Spring-arm length behind the character, cm. */
	UPROPERTY(Config, EditAnywhere, Category = "Camera", meta = (ClampMin = "0.0"))
	float CameraBoomLength = 380.f;

	/** Lowest obstacle top (above the feet, cm) that counts as vaultable rather than a wall. */
	UPROPERTY(Config, EditAnywhere, Category = "Vault", meta = (ClampMin = "0.0"))
	float VaultMinHeight = 40.f;

	/** Highest obstacle top (above the feet, cm) that can still be vaulted. */
	UPROPERTY(Config, EditAnywhere, Category = "Vault", meta = (ClampMin = "0.0"))
	float VaultMaxHeight = 130.f;

	/** How far ahead of the chest the vault probe looks, cm. */
	UPROPERTY(Config, EditAnywhere, Category = "Vault", meta = (ClampMin = "0.0"))
	float VaultReach = 150.f;

	/** Forward launch speed when vaulting, cm/s. */
	UPROPERTY(Config, EditAnywhere, Category = "Vault", meta = (ClampMin = "0.0"))
	float VaultForwardSpeed = 520.f;

	/** Upward launch speed when vaulting, cm/s. */
	UPROPERTY(Config, EditAnywhere, Category = "Vault", meta = (ClampMin = "0.0"))
	float VaultUpSpeed = 520.f;
};
