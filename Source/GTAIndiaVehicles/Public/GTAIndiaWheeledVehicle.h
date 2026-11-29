// Copyright (c) Chowk Interactive. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "GTAIndiaVehicleEntryInterface.h"
#include "GTAIndiaWheeledVehicle.generated.h"

class AGTAIndiaCharacterBase;
class UCameraComponent;
class UGTAIndiaWheeledMovementComponent;
class UInputAction;
class UInputMappingContext;
class USpringArmComponent;
class UStaticMeshComponent;
class UVehicleDataAsset;
struct FInputActionValue;

/**
 * Placeholder hatchback: the first drivable vehicle.
 *
 * Body and wheels are engine primitives sized from a UVehicleDataAsset, so replacing the
 * visuals later is a mesh swap, not a code change. The driver's controller is handed to this
 * pawn on entry (IGTAIndiaVehicleEntryInterface) and given back on exit.
 */
UCLASS(Config = Game)
class GTAINDIAVEHICLES_API AGTAIndiaWheeledVehicle : public APawn, public IGTAIndiaVehicleEntryInterface
{
	GENERATED_BODY()

public:
	AGTAIndiaWheeledVehicle();

	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void PawnClientRestart() override;
	virtual void BeginPlay() override;

	// --- IGTAIndiaVehicleEntryInterface ---
	virtual bool CanBeEnteredBy(APawn* Driver) const override;
	virtual void EnterVehicle(APawn* Driver) override;
	virtual void ExitVehicle() override;
	virtual FString GetEntryPrompt() const override;

	/** Speed shown by debug output and the U12 dashboard, km/h. */
	UFUNCTION(BlueprintPure, Category = "Vehicle")
	float GetSpeedKph() const;

	UVehicleDataAsset* GetVehicleData() const { return VehicleData; }

protected:
	/** Data asset path, e.g. /Game/Data/Vehicles/DA_Hatchback. Overridable per vehicle asset. */
	UPROPERTY(Config, EditDefaultsOnly, Category = "Vehicle")
	FString VehicleDataAssetPath;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Vehicle")
	TObjectPtr<UStaticMeshComponent> Chassis;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Vehicle")
	TArray<TObjectPtr<UStaticMeshComponent>> WheelVisuals;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UCameraComponent> FollowCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Vehicle")
	TObjectPtr<UGTAIndiaWheeledMovementComponent> Movement;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> VehicleMappingContext;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> ThrottleAction;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> SteeringAction;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> BrakeAction;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> HandbrakeAction;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> ExitAction;

	/** The on-foot pawn this vehicle took the controller from; null while parked. */
	UPROPERTY()
	TObjectPtr<AGTAIndiaCharacterBase> DriverCharacter;

	UPROPERTY()
	TObjectPtr<UVehicleDataAsset> VehicleData;

	FTimerHandle SettleCheckTimer;

	void LoadVehicleData();
	void ApplyVehicleData();

	/** Logs position, speed and grounded wheels a few seconds after spawn (headless smoke check). */
	void LogSettleState();

	void OnThrottle(const FInputActionValue& Value);
	void OnSteering(const FInputActionValue& Value);
	void OnBrakeStarted();
	void OnBrakeCompleted();
	void OnHandbrakeStarted();
	void OnHandbrakeCompleted();
	void OnExitRequested();
};
