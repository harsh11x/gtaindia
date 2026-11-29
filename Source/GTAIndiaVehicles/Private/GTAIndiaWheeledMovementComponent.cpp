// Copyright (c) Chowk Interactive. All rights reserved.

#include "GTAIndiaWheeledMovementComponent.h"

#include "CollisionQueryParams.h"
#include "Components/PrimitiveComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GTAIndiaVehicleDataAsset.h"

namespace
{
	/** cm/s -> km/h. */
	constexpr float CmPerSecondToKph = 0.036f;

	/** km/h -> cm/s. */
	constexpr float KphToCmPerSecond = 1.f / CmPerSecondToKph;

	/**
	 * Data assets are authored in Newtons (designer friendly), but Unreal physics works in
	 * kg*cm/s^2: one newton is 100 of those units. Every force is converted here.
	 */
	constexpr float NewtonsToPhysicsUnits = 100.f;
}

UGTAIndiaWheeledMovementComponent::UGTAIndiaWheeledMovementComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
}

void UGTAIndiaWheeledMovementComponent::Configure(UVehicleDataAsset* InData, UPrimitiveComponent* InChassis, const TArray<UStaticMeshComponent*>& InWheelVisuals)
{
	Data = InData;
	Chassis = InChassis;
	Wheels.Reset();

	if (!Data || !Chassis)
	{
		return;
	}

	const float HalfBase = Data->WheelBaseCm * 0.5f;
	const float HalfTrack = Data->TrackWidthCm * 0.5f;

	// Put the spring mounts at the height where the car rests on its springs with the requested
	// ground clearance: mount = wheel radius + the part of the travel still extended at rest.
	// Weight in Newtons needs gravity in m/s^2; the engine reports cm/s^2.
	const float GravityCmS2 = FMath::Abs(GetWorld() ? GetWorld()->GetGravityZ() : -980.f);
	const float StaticLoadPerWheelN = Data->MassKg * (GravityCmS2 / 100.f) / 4.f;
	const float RestCompression = FMath::Clamp(StaticLoadPerWheelN / FMath::Max(Data->SuspensionStiffnessN, 1.f), 0.05f, 0.95f);
	const float MountHeightAboveGround = Data->WheelRadiusCm + Data->SuspensionRestLengthCm * (1.f - RestCompression);
	const float MountZ = MountHeightAboveGround - (Data->GroundClearanceCm + Data->ChassisExtentCm.Z);

	struct FWheelLayout
	{
		float X;
		float Y;
		bool bFront;
	};

	const FWheelLayout Layout[4] = {
		{HalfBase, -HalfTrack, true},
		{HalfBase, HalfTrack, true},
		{-HalfBase, -HalfTrack, false},
		{-HalfBase, HalfTrack, false},
	};

	for (int32 Index = 0; Index < 4; ++Index)
	{
		FGTAIndiaWheelState& Wheel = Wheels.AddDefaulted_GetRef();
		Wheel.MountLocationCm = FVector(Layout[Index].X, Layout[Index].Y, MountZ);
		Wheel.bFront = Layout[Index].bFront;
		Wheel.ContactNormal = FVector::UpVector;
		if (InWheelVisuals.IsValidIndex(Index))
		{
			Wheel.Visual = InWheelVisuals[Index];
		}
	}

	CurrentGear = 0;
	EngineRpm = Data->IdleRpm;
}

void UGTAIndiaWheeledMovementComponent::SetThrottleInput(float Value)
{
	ThrottleInput = FMath::Clamp(Value, -1.f, 1.f);
}

void UGTAIndiaWheeledMovementComponent::SetSteeringInput(float Value)
{
	SteeringInput = FMath::Clamp(Value, -1.f, 1.f);
}

void UGTAIndiaWheeledMovementComponent::SetBrakeInput(float Value)
{
	BrakeInput = FMath::Clamp(Value, 0.f, 1.f);
}

void UGTAIndiaWheeledMovementComponent::SetHandbrakeInput(bool bPressed)
{
	bHandbrake = bPressed;
}

float UGTAIndiaWheeledMovementComponent::GetSpeedCmS() const
{
	return Chassis ? Chassis->GetPhysicsLinearVelocity().Size() : 0.f;
}

float UGTAIndiaWheeledMovementComponent::GetSpeedKph() const
{
	return GetSpeedCmS() * CmPerSecondToKph;
}

void UGTAIndiaWheeledMovementComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!IsReady() || !Chassis->IsSimulatingPhysics() || DeltaTime <= 0.f)
	{
		return;
	}

	SimulateWheels(DeltaTime);
	SimulateDrive(DeltaTime);
	UpdateWheelVisuals(DeltaTime);
}

void UGTAIndiaWheeledMovementComponent::SimulateWheels(float DeltaTime)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const FTransform BodyTransform = Chassis->GetComponentTransform();
	const FVector Up = BodyTransform.GetUnitAxis(EAxis::Z);
	const FVector Right = BodyTransform.GetUnitAxis(EAxis::Y);

	FCollisionQueryParams Params(SCENE_QUERY_STAT(GTAIndiaVehicleWheel), false, GetOwner());

	GroundedWheelCount = 0;

	for (FGTAIndiaWheelState& Wheel : Wheels)
	{
		const FVector Start = BodyTransform.TransformPosition(Wheel.MountLocationCm);
		const FVector End = Start - Up * (Data->SuspensionRestLengthCm + Data->WheelRadiusCm);

		FHitResult Hit;
		Wheel.bGrounded = false;
		Wheel.Compression = 0.f;

		if (!World->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params))
		{
			continue;
		}

		// Only surfaces under the car count; a kerb hit from the side must not push it up.
		if (FVector::DotProduct(Hit.ImpactNormal, Up) < 0.35f)
		{
			continue;
		}

		const float MountToGround = FVector::DotProduct(Start - Hit.ImpactPoint, Up);
		const float SpringLength = FMath::Max(MountToGround - Data->WheelRadiusCm, 0.f);

		Wheel.bGrounded = true;
		Wheel.Compression = FMath::Clamp(1.f - SpringLength / Data->SuspensionRestLengthCm, 0.f, 1.f);
		Wheel.ContactPoint = Hit.ImpactPoint;
		Wheel.ContactNormal = Hit.ImpactNormal;
		++GroundedWheelCount;

		const FVector PointVelocity = Chassis->GetPhysicsLinearVelocityAtPoint(Hit.ImpactPoint);

		// Spring + damper along the chassis up axis.
		const float CompressionSpeed = -FVector::DotProduct(PointVelocity, Up);
		const float SpringForce = Data->SuspensionStiffnessN * Wheel.Compression;
		const float DampingForce = Data->SuspensionDampingNs * (CompressionSpeed / 100.f);
		Chassis->AddForceAtLocation(Up * FMath::Max(SpringForce + DampingForce, 0.f) * NewtonsToPhysicsUnits, Hit.ImpactPoint);

		// Tyre lateral grip: resist sideways sliding at the contact patch.
		const float LateralSpeed = FVector::DotProduct(PointVelocity, Right);
		const float GripScale = bHandbrake ? Data->HandbrakeGripScale : 1.f;
		const float GripForce = FMath::Clamp(Data->LateralGripNPerCmS * LateralSpeed, -Data->MaxLateralGripN, Data->MaxLateralGripN);
		Chassis->AddForceAtLocation(-Right * GripForce * GripScale * NewtonsToPhysicsUnits, Hit.ImpactPoint);
	}
}

void UGTAIndiaWheeledMovementComponent::SimulateDrive(float DeltaTime)
{
	const FTransform BodyTransform = Chassis->GetComponentTransform();
	const FVector Forward = BodyTransform.GetUnitAxis(EAxis::X);
	const FVector Up = BodyTransform.GetUnitAxis(EAxis::Z);

	const FVector Velocity = Chassis->GetPhysicsLinearVelocity();
	const float ForwardSpeed = FVector::DotProduct(Velocity, Forward);
	const float AbsSpeed = FMath::Abs(ForwardSpeed);
	const float MaxSpeedCmS = Data->MaxSpeedKph * KphToCmPerSecond;

	LastForwardSpeedCmS = ForwardSpeed;

	// Steering rack: smooth towards the requested angle.
	const float SteerInterpSpeed = Data->SteeringRateDegPerSec / FMath::Max(Data->MaxSteeringAngleDeg, 1.f);
	CurrentSteering = FMath::FInterpTo(CurrentSteering, SteeringInput, DeltaTime, SteerInterpSpeed);

	// Reverse is selected by holding back while (nearly) stopped; otherwise the box shifts up.
	if (ThrottleInput < -0.1f && ForwardSpeed < 30.f && BrakeInput < 0.1f)
	{
		CurrentGear = -1;
	}
	else if (CurrentGear < 0 && ForwardSpeed > -30.f && ThrottleInput > 0.1f)
	{
		CurrentGear = 0;
	}

	if (CurrentGear >= 0)
	{
		CurrentGear = SelectGearForSpeed(AbsSpeed, *Data, CurrentGear);
	}

	const float RatioMagnitude = CurrentGear < 0 ? Data->ReverseGearRatio : Data->GearRatios[FMath::Clamp(CurrentGear, 0, Data->GearRatios.Num() - 1)];
	const float SignedRatio = CurrentGear < 0 ? -RatioMagnitude : RatioMagnitude;
	EngineRpm = ComputeEngineRpm(AbsSpeed, RatioMagnitude, Data->FinalDriveRatio, Data->WheelRadiusCm, Data->IdleRpm);

	const float TorqueNm = Data->SampleTorqueNm(EngineRpm);
	const float WheelRadiusM = FMath::Max(Data->WheelRadiusCm, 1.f) / 100.f;
	float DriveForceN = ThrottleInput * TorqueNm * SignedRatio * Data->FinalDriveRatio / WheelRadiusM * Data->DrivetrainEfficiency;

	// Speed limiter and a soft fade near top speed instead of a hard cut.
	if (AbsSpeed > MaxSpeedCmS * 0.97f)
	{
		DriveForceN = 0.f;
	}
	else if (AbsSpeed > MaxSpeedCmS * 0.85f)
	{
		DriveForceN *= 1.f - (AbsSpeed - MaxSpeedCmS * 0.85f) / (MaxSpeedCmS * 0.12f);
	}

	if (FMath::Abs(DriveForceN) > 1.f && GroundedWheelCount > 0)
	{
		// Rear-wheel drive: split the force across the grounded rear wheels.
		int32 DrivenWheels = 0;
		for (const FGTAIndiaWheelState& Wheel : Wheels)
		{
			if (!Wheel.bFront && Wheel.bGrounded)
			{
				++DrivenWheels;
			}
		}

		if (DrivenWheels > 0)
		{
			for (const FGTAIndiaWheelState& Wheel : Wheels)
			{
				if (!Wheel.bFront && Wheel.bGrounded)
				{
					Chassis->AddForceAtLocation(Forward * (DriveForceN / DrivenWheels) * NewtonsToPhysicsUnits, Wheel.ContactPoint);
				}
			}
		}
	}

	// Foot brake: opposes the direction of travel, never reverses it.
	if (BrakeInput > 0.01f && AbsSpeed > 5.f && GroundedWheelCount > 0)
	{
		const float Direction = -FMath::Sign(ForwardSpeed);
		const float BrakeForce = Data->BrakeForceN * BrakeInput * (static_cast<float>(GroundedWheelCount) / 4.f);
		Chassis->AddForceAtLocation(Forward * (Direction * BrakeForce) * NewtonsToPhysicsUnits, Chassis->GetComponentLocation());
	}

	if (bHandbrake && AbsSpeed > 5.f)
	{
		const float Direction = -FMath::Sign(ForwardSpeed);
		for (const FGTAIndiaWheelState& Wheel : Wheels)
		{
			if (!Wheel.bFront && Wheel.bGrounded)
			{
				Chassis->AddForceAtLocation(Forward * (Direction * Data->HandbrakeForceN * 0.5f) * NewtonsToPhysicsUnits, Wheel.ContactPoint);
			}
		}
	}

	// Yaw from steering: authority ramps in with speed, then eases off at the top end.
	const float SpeedRatio = FMath::Clamp(AbsSpeed / FMath::Max(MaxSpeedCmS, 1.f), 0.f, 1.f);
	const float SpeedAuthority = FMath::Clamp(SpeedRatio * 2.5f, 0.f, 1.f) * (1.f - 0.4f * SpeedRatio);
	const float TravelSign = FMath::Abs(ForwardSpeed) > 1.f ? FMath::Sign(ForwardSpeed) : 1.f;
	const float YawTorque = Data->SteeringYawTorque * CurrentSteering * SpeedAuthority * TravelSign;
	Chassis->AddTorqueInRadians(Up * YawTorque, NAME_None, false);

	// Mild yaw damping keeps the placeholder from spinning like a top at low speed.
	Chassis->AddTorqueInRadians(-Up * Chassis->GetPhysicsAngularVelocityInRadians().Z * Data->YawDampingTorque, NAME_None, false);
}

void UGTAIndiaWheeledMovementComponent::UpdateWheelVisuals(float DeltaTime)
{
	const FTransform BodyTransform = Chassis->GetComponentTransform();
	const FVector Up = BodyTransform.GetUnitAxis(EAxis::Z);
	const FQuat BaseOrientation(FRotator(0.f, 0.f, 90.f));
	const float WheelCircumferenceCm = 2.f * PI * FMath::Max(Data->WheelRadiusCm, 1.f);

	for (FGTAIndiaWheelState& Wheel : Wheels)
	{
		Wheel.SpinAngleDeg = FMath::Fmod(Wheel.SpinAngleDeg + (LastForwardSpeedCmS * DeltaTime / WheelCircumferenceCm) * 360.f, 360.f);
		Wheel.SteerAngleDeg = Wheel.bFront ? CurrentSteering * Data->MaxSteeringAngleDeg : 0.f;

		if (!Wheel.Visual)
		{
			continue;
		}

		const FVector TargetLocation = Wheel.bGrounded
			? Wheel.ContactPoint + Wheel.ContactNormal * Data->WheelRadiusCm
			: BodyTransform.TransformPosition(Wheel.MountLocationCm - FVector(0.f, 0.f, Data->SuspensionRestLengthCm + Data->WheelRadiusCm * 0.5f));

		const FQuat SteerRotation(FVector::UpVector, FMath::DegreesToRadians(Wheel.SteerAngleDeg));
		const FQuat SpinRotation(FVector::RightVector, FMath::DegreesToRadians(Wheel.SpinAngleDeg));
		Wheel.Visual->SetWorldLocationAndRotation(TargetLocation, BodyTransform.GetRotation() * SteerRotation * SpinRotation * BaseOrientation);
	}
}

float UGTAIndiaWheeledMovementComponent::ComputeEngineRpm(float SpeedCmS, float GearRatio, float FinalDriveRatio, float WheelRadiusCm, float IdleRpm)
{
	const float CircumferenceCm = 2.f * PI * FMath::Max(WheelRadiusCm, 1.f);
	const float WheelRpm = (FMath::Abs(SpeedCmS) * 60.f) / CircumferenceCm;
	return FMath::Max(WheelRpm * FMath::Abs(GearRatio) * FMath::Max(FinalDriveRatio, 0.f), IdleRpm);
}

int32 UGTAIndiaWheeledMovementComponent::SelectGearForSpeed(float SpeedCmS, const UVehicleDataAsset& VehicleData, int32 CurrentGear)
{
	const int32 GearCount = VehicleData.GearRatios.Num();
	if (GearCount == 0)
	{
		return 0;
	}

	int32 Gear = FMath::Clamp(CurrentGear, 0, GearCount - 1);

	auto RpmInGear = [&VehicleData, SpeedCmS](int32 InGear)
	{
		return ComputeEngineRpm(SpeedCmS, VehicleData.GearRatios[InGear], VehicleData.FinalDriveRatio, VehicleData.WheelRadiusCm, VehicleData.IdleRpm);
	};

	float Rpm = RpmInGear(Gear);
	while (Gear + 1 < GearCount && Rpm > VehicleData.UpShiftRpm)
	{
		++Gear;
		Rpm = RpmInGear(Gear);
	}

	while (Gear > 0 && Rpm < VehicleData.DownShiftRpm)
	{
		--Gear;
		Rpm = RpmInGear(Gear);
	}

	return Gear;
}
