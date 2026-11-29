// Copyright (c) Chowk Interactive. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GTAIndiaWheeledMovementComponent.generated.h"

class UPrimitiveComponent;
class UStaticMeshComponent;
class UVehicleDataAsset;

/** Per-wheel state kept between physics ticks. */
USTRUCT()
struct FGTAIndiaWheelState
{
	GENERATED_BODY()

	/** Mount point in chassis space, cm. */
	UPROPERTY()
	FVector MountLocationCm = FVector::ZeroVector;

	/** Last ground hit, world space. */
	UPROPERTY()
	FVector ContactPoint = FVector::ZeroVector;

	UPROPERTY()
	FVector ContactNormal = FVector::UpVector;

	/** 0 = fully extended, 1 = bump stop. */
	UPROPERTY()
	float Compression = 0.f;

	UPROPERTY()
	bool bGrounded = false;

	UPROPERTY()
	float SteerAngleDeg = 0.f;

	UPROPERTY()
	float SpinAngleDeg = 0.f;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Visual = nullptr;

	/** Not a UPROPERTY: plain layout flag, no need to serialise. */
	bool bFront = false;
};

/**
 * Placeholder raycast vehicle simulation on a Chaos rigid body.
 *
 * Why not UChaosWheeledVehicleMovementComponent: the Chaos wheeled pawn requires a
 * USkeletalMeshComponent chassis with a physics asset and wheel bones, i.e. an imported
 * skeletal mesh. Until that asset exists (docs/ART_NEEDS.md) this component drives the same
 * rigid body with raycast suspension, engine/brake forces and a lateral grip model, so
 * walk + drive is playable now. Swap in the Chaos component when the real chassis arrives.
 */
UCLASS(ClassGroup = (GTAIndia), meta = (BlueprintSpawnableComponent))
class GTAINDIAVEHICLES_API UGTAIndiaWheeledMovementComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UGTAIndiaWheeledMovementComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Called by the pawn once it has loaded its data asset. */
	void Configure(UVehicleDataAsset* InData, UPrimitiveComponent* InChassis, const TArray<UStaticMeshComponent*>& InWheelVisuals);

	void SetThrottleInput(float Value);
	void SetSteeringInput(float Value);
	void SetBrakeInput(float Value);
	void SetHandbrakeInput(bool bPressed);

	float GetSpeedCmS() const;
	float GetSpeedKph() const;

	/** 0-based forward gear, or -1 while reversing. */
	int32 GetGear() const { return CurrentGear; }
	float GetEngineRpm() const { return EngineRpm; }
	int32 GetGroundedWheelCount() const { return GroundedWheelCount; }
	bool IsReady() const { return Data != nullptr && Chassis != nullptr; }

	/** Engine RPM implied by road speed in a given gear. Pure, unit tested. */
	static float ComputeEngineRpm(float SpeedCmS, float GearRatio, float FinalDriveRatio, float WheelRadiusCm, float IdleRpm);

	/** Simple automatic gearbox: picks the gear this road speed belongs in. Pure, unit tested. */
	static int32 SelectGearForSpeed(float SpeedCmS, const UVehicleDataAsset& VehicleData, int32 CurrentGear);

protected:
	void SimulateWheels(float DeltaTime);
	void SimulateDrive(float DeltaTime);
	void UpdateWheelVisuals(float DeltaTime);

	UPROPERTY()
	TObjectPtr<UVehicleDataAsset> Data;

	UPROPERTY()
	TObjectPtr<UPrimitiveComponent> Chassis;

	UPROPERTY()
	TArray<FGTAIndiaWheelState> Wheels;

	float ThrottleInput = 0.f;
	float SteeringInput = 0.f;
	float CurrentSteering = 0.f;
	float BrakeInput = 0.f;
	bool bHandbrake = false;

	int32 CurrentGear = 0;
	int32 GroundedWheelCount = 0;
	float EngineRpm = 0.f;
	float LastForwardSpeedCmS = 0.f;
};
