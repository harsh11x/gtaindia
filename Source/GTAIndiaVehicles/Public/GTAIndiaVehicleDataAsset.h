// Copyright (c) Chowk Interactive. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GTAIndiaVehicleDataAsset.generated.h"

/**
 * One drivable vehicle's data: body size, mass, drivetrain, suspension and camera.
 *
 * Every number the vehicle pawn and its movement component use comes from here, so tuning a
 * car never needs a recompile, and a new vehicle is a new asset (see
 * Content/Python/make_vehicle_assets.py). Units are centimetres, kilograms, Newtons,
 * Newton-metres and degrees, because UE works in cm.
 */
UCLASS(BlueprintType)
class GTAINDIAVEHICLES_API UVehicleDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UVehicleDataAsset();

	/** Shown in the HUD entry prompt. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Identity")
	FText DisplayName;

	/** Kerb mass including driver, kg. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Body", meta = (ClampMin = "100.0", Units = "kg"))
	float MassKg = 1180.f;

	/** Half-size of the collision box, cm (a 4.1 m x 1.75 m x 1.15 m hatchback). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Body", meta = (Units = "cm"))
	FVector ChassisExtentCm = FVector(205.f, 87.f, 57.f);

	/** Chassis floor height above the road at rest, cm. Sets the spring mount height. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Body", meta = (ClampMin = "1.0", Units = "cm"))
	float GroundClearanceCm = 16.f;

	/** Wheel radius, cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wheels", meta = (ClampMin = "5.0", Units = "cm"))
	float WheelRadiusCm = 32.f;

	/** Wheel width, cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wheels", meta = (ClampMin = "5.0", Units = "cm"))
	float WheelWidthCm = 22.f;

	/** Distance between the front and rear axle, cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wheels", meta = (ClampMin = "50.0", Units = "cm"))
	float WheelBaseCm = 250.f;

	/** Distance between left and right wheel centres, cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wheels", meta = (ClampMin = "50.0", Units = "cm"))
	float TrackWidthCm = 148.f;

	/** Suspension travel at rest, cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Suspension", meta = (ClampMin = "1.0", Units = "cm"))
	float SuspensionRestLengthCm = 24.f;

	/** Spring rate, Newtons per unit of compression (0..1). 4 x 9000 holds a 1180 kg car at ~32%. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Suspension", meta = (ClampMin = "100.0"))
	float SuspensionStiffnessN = 9000.f;

	/** Damper rate, Newtons per m/s of compression speed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Suspension", meta = (ClampMin = "0.0"))
	float SuspensionDampingNs = 1200.f;

	/** Peak engine torque, Nm. Used when the curve below is empty. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drivetrain", meta = (ClampMin = "1.0", Units = "Nm"))
	float MaxEngineTorqueNm = 180.f;

	/** Torque curve points: X = engine RPM, Y = Newton-metres. Interpolated linearly. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drivetrain")
	TArray<FVector2D> TorqueCurve = {
		FVector2D(800.f, 105.f),
		FVector2D(2200.f, 165.f),
		FVector2D(4200.f, 180.f),
		FVector2D(6000.f, 140.f)};

	/** Forward gear ratios, first to top. Must be strictly descending. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drivetrain")
	TArray<float> GearRatios = {3.6f, 2.1f, 1.4f, 1.0f, 0.8f};

	/** Reverse gear ratio (positive magnitude). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drivetrain", meta = (ClampMin = "0.1"))
	float ReverseGearRatio = 3.4f;

	/** Final drive ratio. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drivetrain", meta = (ClampMin = "0.1"))
	float FinalDriveRatio = 3.7f;

	/** Fraction of crank torque that reaches the wheels. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drivetrain", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float DrivetrainEfficiency = 0.85f;

	/** Engine speed held when stationary, RPM. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drivetrain", meta = (ClampMin = "100.0"))
	float IdleRpm = 800.f;

	/** Redline, RPM. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drivetrain", meta = (ClampMin = "1000.0"))
	float MaxRpm = 6500.f;

	/** Automatic gearbox upshift threshold, RPM. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drivetrain", meta = (ClampMin = "1000.0"))
	float UpShiftRpm = 5500.f;

	/** Automatic gearbox downshift threshold, RPM. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drivetrain", meta = (ClampMin = "500.0"))
	float DownShiftRpm = 1900.f;

	/** Top speed at the limiter, km/h. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drivetrain", meta = (ClampMin = "10.0", Units = "km/h"))
	float MaxSpeedKph = 160.f;

	/** Maximum road-wheel steering angle, degrees. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Handling", meta = (ClampMin = "1.0", ClampMax = "60.0", Units = "deg"))
	float MaxSteeringAngleDeg = 32.f;

	/** How fast the steering rack reaches full lock, degrees per second. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Handling", meta = (ClampMin = "10.0"))
	float SteeringRateDegPerSec = 180.f;

	/** Yaw torque authority at speed, kg*cm^2/s^2. Scaled by speed in the movement component. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Handling", meta = (ClampMin = "0.0"))
	float SteeringYawTorque = 12000000.f;

	/** Sideways grip per cm/s of lateral slip, per wheel. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Handling", meta = (ClampMin = "0.0"))
	float LateralGripNPerCmS = 12.f;

	/** Per-wheel sideways grip ceiling, N. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Handling", meta = (ClampMin = "0.0"))
	float MaxLateralGripN = 2500.f;

	/** Grip multiplier while the handbrake is held (lower = slides). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Handling", meta = (ClampMin = "0.05", ClampMax = "1.0"))
	float HandbrakeGripScale = 0.35f;

	/** Yaw damping torque per rad/s of spin, kg*cm^2/s^2. Stops the placeholder spinning. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Handling", meta = (ClampMin = "0.0"))
	float YawDampingTorque = 8000000.f;

	/** Foot brake force, N, split over the wheels that touch the ground. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Handling", meta = (ClampMin = "0.0"))
	float BrakeForceN = 14000.f;

	/** Handbrake force applied to the rear axle, N. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Handling", meta = (ClampMin = "0.0"))
	float HandbrakeForceN = 9000.f;

	/** Driver seat position in chassis space, cm. +Y is the right-hand side (Indian RHD cars). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera", meta = (Units = "cm"))
	FVector DriverSeatOffsetCm = FVector(15.f, 34.f, 45.f);

	/** Chase camera distance behind the car, cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "100.0", Units = "cm"))
	float ChaseCameraDistanceCm = 650.f;

	/** Chase camera height above the car, cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "0.0", Units = "cm"))
	float ChaseCameraHeightCm = 135.f;

	/** Linear interpolation of the torque curve at EngineRpm; falls back to MaxEngineTorqueNm. */
	float SampleTorqueNm(float EngineRpm) const;

	/** True when every value a simulation needs is sane. OutError explains the first failure. */
	bool Validate(FText& OutError) const;
};
